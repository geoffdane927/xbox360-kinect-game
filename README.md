# Xbox 360 Kinect Arcade Blaster

A native Xbox 360 XDK game prototype: first-person arcade blaster controlled by Kinect body gestures. The player sees first-person arms and a toy Nerf-style blaster; targets are selected automatically from visible enemies.

## Gameplay

- **Walk:** alternate left/right knee lifts while walking in place. Forward speed is based on lift cadence, with a dead zone to prevent idle drift.
- **Turn:** lean your torso left/right. The game applies a smoothed yaw turn.
- **Shoot:** raise both hands above shoulder height. A rising-edge gesture fires one dart, consuming one of the five loaded rounds.
- **Reload:** move the left hand below chest height, then raise it above chest height again. The magazine is removed and a fresh five-round magazine is inserted with a short animation.
- **Targeting:** each shot selects the visible enemy nearest the screen center (screen-space auto-aim). Enemies outside the camera view cannot be hit.
- **View:** first-person arms and a toy blaster remain visible at the bottom of the screen.

## Project status and platform boundary

This repository starts with the gameplay/state-machine layer and an XDK integration contract. It is **not yet a complete deployable XEX**. The exact Kinect skeleton acquisition calls and Avatar/Kinect runtime libraries depend on the installed Xbox 360 XDK/Kinect SDK version and must be wired in the platform adapter. Do not substitute Windows Kinect SDK calls: those are not Xbox 360 XDK APIs.

The game core is intentionally standard C++ and has no dependency on Windows Kinect headers. A platform layer must:
1. Initialize the Kinect sensor using the Xbox 360 Kinect SDK supplied with the developer's XDK.
2. Convert its tracked skeleton into `KinectFrame` values (normalized body coordinates, in metres or consistent normalized units).
3. Call `Game::Update` once per frame and render the returned state using the XDK's Direct3D 9 interfaces.
4. Supply the XDK's supported audio/input/device lifecycle handling.

## KinectFrame coordinate convention

- X increases toward the player's right.
- Y increases upward.
- Z increases toward the sensor (the adapter may invert its native depth axis).
- All body points must use the same coordinate space and units.
- `tracked` must be false when the skeleton is not reliably tracked.

The gesture thresholds are centralized in `game_logic.h` so they can be calibrated for a particular sensor/player distance.

## Files

- `src/game_logic.h/.cpp`: gameplay, movement, gesture edges, five-round magazine, reload timing, screen-space auto-target selection.
- `src/platform_contract.h`: boundary between the XDK/Kinect adapter and game core.
- `docs/XDK_INTEGRATION.md`: integration checklist for the native XDK shell.

## Build

Compile `src/game_logic.cpp` as part of the Xbox 360 XDK C++ project. The core uses C++03-compatible language features. Add the platform shell and the XDK Kinect SDK libraries for the exact installed SDK before building a XEX. A PC build can compile the core for logic testing, but is not a substitute for the Xbox 360 target.
