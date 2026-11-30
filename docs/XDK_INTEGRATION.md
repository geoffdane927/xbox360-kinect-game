# Xbox 360 XDK integration checklist

This file deliberately separates confirmed game rules from SDK-version-specific platform code.

## 1. Create the native title shell

Create an Xbox 360 C++ title project in the installed Xbox 360 XDK/Visual Studio environment. Add `src/game_logic.cpp`; include `src/`. Configure the target as Xbox 360 Release/Debug and link the XDK Direct3D 9 and normal title-system libraries used by your installed XDK templates.

The repository does not guess an entry-point macro, device-creation signature, Kinect import library, or Kinect header name. These differ between SDK drops and sample environments. Copy those pieces from the matching Xbox 360 Kinect sample installed with your XDK.

## 2. Implement KinectSource

Implement `IKinectSource` using the Xbox 360 Kinect runtime shipped for your XDK. Map a tracked skeleton to `KinectFrame`:

- `head`, `chest`, `leftHand`, `rightHand`, `leftKnee`, `rightKnee`, `torso`.
- Use one coordinate system for all joints.
- Set `tracked=false` on skeleton loss; do not feed stale joint positions.
- Calibrate Y thresholds against the chest/head at the normal play distance.

Do not include Windows-only `NuiApi.h` or call the Windows Kinect NUI API in the Xbox 360 title.

## 3. Implement the renderer

Use the Xbox 360 XDK's Direct3D 9 device and title render loop. Render a first-person camera with:
- A toy foam-dart blaster model attached to the right-hand view pose.
- Two forearms/hands visible at the lower edge of the view.
- A five-round ammo HUD, score, and reload animation.
- Enemies as simple colored 3D targets.

For the first playable pass, procedural low-poly arms/blaster and simple target meshes are sufficient; no external model assets are required.

## 4. Connect auto-aim

After updating the camera, call `ProjectEnemies` to project each active enemy into normalized screen space. When the both-hands-raised gesture fires, call `FireAtTarget` with those arrays. The nearest visible enemy to screen centre inside the 0.30 normalized-radius aim cone is hit. Expand that cone for easier arcade play if desired.

## 5. Frame loop

1. Read delta time.
2. Get the latest Kinect frame.
3. Call `Game::Update(frame, dt)`.
4. Update camera from `GameState::yaw` and player position.
5. Project enemies and resolve a new shot when the fire gesture edge occurs.
6. Render world, enemies, arms/blaster, and HUD.
7. Present the frame.

## 6. Current limitations to address in the platform pass

- Kinect sensor initialization/tracking is not implemented in this portable core.
- Avatar rendering is not used for this game: the requested first-person view shows arms, so the player's full Xbox Avatar is not visible. Avatar APIs are unnecessary for this camera style.
- Enemy spawning/waves, sound, collision, pause/menu, and calibration UI remain platform/gameplay additions.
- A complete XEX build requires the exact XDK/Kinect SDK installed and configured.
