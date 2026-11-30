#ifndef KINECT_ARCADE_GAME_LOGIC_H
#define KINECT_ARCADE_GAME_LOGIC_H

#include <stddef.h>

namespace ArcadeBlaster {

static const int MAX_ENEMIES = 16;
static const int MAGAZINE_CAPACITY = 5;

struct Vec3 {
    float x, y, z;
    Vec3() : x(0), y(0), z(0) {}
    Vec3(float px, float py, float pz) : x(px), y(py), z(pz) {}
};

struct KinectFrame {
    bool tracked;
    Vec3 head;
    Vec3 chest;
    Vec3 leftHand;
    Vec3 rightHand;
    Vec3 leftKnee;
    Vec3 rightKnee;
    Vec3 torso;
    KinectFrame() : tracked(false) {}
};

struct Enemy {
    Vec3 position;
    bool active;
    int hitPoints;
    Enemy() : active(false), hitPoints(1) {}
};

struct GameState {
    float playerX;
    float playerZ;
    float yaw;
    float walkSpeed;
    int ammo;
    int score;
    bool reloading;
    bool shotFired; // one-frame pulse set when the raised-hands gesture fires
    float reloadTime;
    float shotFlash;
    float recoil;
    bool leftHandDownLatched;
    bool bothHandsWereRaised;
    int targetIndex;
    Enemy enemies[MAX_ENEMIES];
    int enemyCount;

    GameState();
};

class Game {
public:
    Game();
    void Reset();
    void Update(const KinectFrame& frame, float deltaSeconds);
    const GameState& State() const { return m_state; }

    // Screen-space target selection. Coordinates are normalized to [-1,+1],
    // where (0,0) is screen centre. Smaller distance to centre wins.
    int SelectTarget(const float* screenX, const float* screenY,
                     const bool* visible, int count) const;

    // Call from the renderer after projecting active enemies through the
    // current first-person camera. Returns true when the current shot hit.
    bool FireAtTarget(const float* screenX, const float* screenY,
                      const bool* visible, int count);

private:
    GameState m_state;
    float m_walkPhase;
    float m_lastKneeDifference;
    float m_shotCooldown;

    void UpdateMovement(const KinectFrame& frame, float dt);
    void UpdateGestures(const KinectFrame& frame, float dt);
    void BeginReload();
};

} // namespace ArcadeBlaster
#endif
