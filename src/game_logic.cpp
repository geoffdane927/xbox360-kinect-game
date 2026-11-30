#include "game_logic.h"

namespace ArcadeBlaster {

static float Clamp(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}
static float Abs(float v) { return v < 0.0f ? -v : v; }

GameState::GameState()
    : playerX(0), playerZ(0), yaw(0), walkSpeed(0), ammo(MAGAZINE_CAPACITY),
      score(0), reloading(false), shotFired(false), reloadTime(0), shotFlash(0), recoil(0),
      leftHandDownLatched(false), bothHandsWereRaised(false),
      targetIndex(-1), enemyCount(0) {}

Game::Game() { Reset(); }

void Game::Reset() {
    m_state = GameState();
    m_walkPhase = 0.0f;
    m_lastKneeDifference = 0.0f;
    m_shotCooldown = 0.0f;

    // A small starter wave. The renderer may replace/spawn enemies later.
    m_state.enemyCount = 5;
    m_state.enemies[0].position = Vec3(-2.0f, 0.0f, 8.0f);
    m_state.enemies[1].position = Vec3(-1.0f, 0.0f, 11.0f);
    m_state.enemies[2].position = Vec3(0.5f, 0.0f, 9.0f);
    m_state.enemies[3].position = Vec3(2.0f, 0.0f, 12.0f);
    m_state.enemies[4].position = Vec3(3.0f, 0.0f, 7.0f);
    for (int i = 0; i < m_state.enemyCount; ++i) {
        m_state.enemies[i].active = true;
        m_state.enemies[i].hitPoints = 1;
    }
}

void Game::UpdateMovement(const KinectFrame& f, float dt) {
    if (!f.tracked) {
        m_state.walkSpeed *= 0.90f;
        return;
    }

    // Walking-in-place detection: knee height difference changes as legs
    // alternate. A cadence accumulator converts repeated lifts into movement.
    const float kneeDiff = f.leftKnee.y - f.rightKnee.y;
    const float delta = Abs(kneeDiff - m_lastKneeDifference);
    m_lastKneeDifference = kneeDiff;

    if (delta > 0.035f) m_walkPhase += delta * 5.0f;
    if (m_walkPhase > 1.0f) m_walkPhase = 1.0f;
    m_walkPhase -= dt * 0.65f;
    if (m_walkPhase < 0.0f) m_walkPhase = 0.0f;

    const float desiredSpeed = (m_walkPhase > 0.12f) ? (2.0f + 2.0f * m_walkPhase) : 0.0f;
    m_state.walkSpeed += (desiredSpeed - m_state.walkSpeed) * Clamp(dt * 5.0f, 0.0f, 1.0f);
    m_state.playerZ += m_state.walkSpeed * dt;

    // Torso lean is normalized by shoulder/body width by the adapter.
    // A modest dead zone avoids turning from natural tracking noise.
    float lean = f.torso.x - f.chest.x;
    if (Abs(lean) < 0.07f) lean = 0.0f;
    m_state.yaw += Clamp(lean * 2.2f, -1.8f, 1.8f) * dt;
}

void Game::BeginReload() {
    if (!m_state.reloading && m_state.ammo < MAGAZINE_CAPACITY) {
        m_state.reloading = true;
        m_state.reloadTime = 0.0f;
        m_state.targetIndex = -1;
    }
}

void Game::UpdateGestures(const KinectFrame& f, float dt) {
    if (!f.tracked) {
        m_state.bothHandsWereRaised = false;
        return;
    }

    // Chest-relative thresholds are robust to player height and sensor range.
    const bool leftBelowChest = f.leftHand.y < f.chest.y - 0.16f;
    const bool leftAboveChest = f.leftHand.y > f.chest.y + 0.10f;
    if (leftBelowChest) m_state.leftHandDownLatched = true;
    if (m_state.leftHandDownLatched && leftAboveChest) {
        BeginReload();
        m_state.leftHandDownLatched = false;
    }

    const bool bothRaised =
        f.leftHand.y > f.head.y - 0.18f &&
        f.rightHand.y > f.head.y - 0.18f;
    if (bothRaised && !m_state.bothHandsWereRaised &&
        !m_state.reloading && m_shotCooldown <= 0.0f) {
        if (m_state.ammo > 0) {
            --m_state.ammo;
            m_state.shotFired = true;
            m_state.shotFlash = 0.10f;
            m_state.recoil = 1.0f;
            m_shotCooldown = 0.28f;
            // Target selection is performed by FireAtTarget once the renderer
            // has supplied current camera projections for visible enemies.
        }
    }
    m_state.bothHandsWereRaised = bothRaised;
}

void Game::Update(const KinectFrame& frame, float deltaSeconds) {
    m_state.shotFired = false;
    const float dt = Clamp(deltaSeconds, 0.0f, 0.05f);
    if (m_shotCooldown > 0.0f) m_shotCooldown -= dt;
    if (m_state.shotFlash > 0.0f) m_state.shotFlash -= dt;
    if (m_state.recoil > 0.0f) m_state.recoil -= dt * 5.0f;
    if (m_state.recoil < 0.0f) m_state.recoil = 0.0f;

    if (m_state.reloading) {
        m_state.reloadTime += dt;
        if (m_state.reloadTime >= 1.35f) {
            m_state.ammo = MAGAZINE_CAPACITY;
            m_state.reloading = false;
            m_state.reloadTime = 0.0f;
        }
    }

    UpdateMovement(frame, dt);
    UpdateGestures(frame, dt);
}

int Game::SelectTarget(const float* sx, const float* sy,
                       const bool* visible, int count) const {
    int best = -1;
    float bestDistance = 0.30f * 0.30f; // generous arcade auto-aim cone
    if (!sx || !sy || !visible) return -1;
    if (count > m_state.enemyCount) count = m_state.enemyCount;
    for (int i = 0; i < count; ++i) {
        if (!visible[i] || !m_state.enemies[i].active) continue;
        const float d = sx[i] * sx[i] + sy[i] * sy[i];
        if (d < bestDistance) {
            bestDistance = d;
            best = i;
        }
    }
    return best;
}

bool Game::FireAtTarget(const float* sx, const float* sy,
                        const bool* visible, int count) {
    // The fire gesture already consumes a round. Call only when State().shotFired
    // is true; this resolves that shot against projected, visible enemies.
    const int target = SelectTarget(sx, sy, visible, count);
    m_state.targetIndex = target;
    if (target < 0) return false;
    m_state.enemies[target].active = false;
    ++m_state.score;
    return true;
}

} // namespace ArcadeBlaster
