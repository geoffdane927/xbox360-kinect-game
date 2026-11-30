#ifndef KINECT_ARCADE_PLATFORM_CONTRACT_H
#define KINECT_ARCADE_PLATFORM_CONTRACT_H

#include "game_logic.h"

// Implement this boundary in the Xbox 360 XDK/Kinect-specific application
// shell. Keep vendor-specific Kinect types out of the portable game core.
namespace ArcadeBlaster {

class IKinectSource {
public:
    virtual ~IKinectSource() {}
    virtual bool Initialize() = 0;
    virtual void Shutdown() = 0;
    virtual bool GetLatestFrame(KinectFrame& outFrame) = 0;
};

class IGameRenderer {
public:
    virtual ~IGameRenderer() {}
    virtual bool Initialize() = 0;
    virtual void Shutdown() = 0;
    virtual void BeginFrame() = 0;
    virtual void DrawFirstPersonArmsAndToyBlaster(float recoil,
                                                   float reloadProgress,
                                                   bool reloading) = 0;
    virtual void DrawWorldAndEnemies(const GameState& state) = 0;
    virtual void DrawHud(int ammo, int score, bool reloading) = 0;
    virtual void EndFrame() = 0;

    // Project active enemy positions through the current camera. Results are
    // normalized screen coordinates in [-1,+1], with visibility flags.
    virtual void ProjectEnemies(const GameState& state,
                                float* outX, float* outY,
                                bool* outVisible, int capacity) = 0;
};

} // namespace ArcadeBlaster
#endif
