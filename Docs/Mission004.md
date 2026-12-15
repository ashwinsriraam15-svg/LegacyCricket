# Mission 004 | First Ball

## Rendered evidence

[Watch the 13.1-second delivery and quarter-speed replay](../Saved/FirstBall/FirstBall.mp4). The Unreal game executable ran offscreen. Blender's video sequencer encoded 393 actual 1440 × 810 PNG frames at 30 fps into H.264. The live portion advanced by 1/30 s per captured frame. This is a frame-stepped recording, separate from the real-time profile. The replay sampled the same recorded states. The MP4 container was checked for duration, dimensions and sample count.

The first standard-surface trial released at 132.8 km/h from 2.18 m above the pitch. The first bounce was 4.56 m short of the striker's wicket. The ball left the pitch at 107.7 km/h. A straight drive made contact about 0.487 s after release. The ball continued under physics until leaving the supported region. The result was **Fielding needed**, with zero scorebook entries. The 120-trial CSV cycles through surfaces and begins on soft, so its first row is a different surface.

| Stage | Captured image |
|---|---|
| Run-up | [End-on camera](../Saved/FirstBall/Frames/Ball0050.png) |
| Delivery action | [Hand at the top of the action](../Saved/FirstBall/Frames/Ball0257.png) |
| Release | [Ball leaving the hand](../Saved/FirstBall/Frames/Ball0258.png) |
| Flight | [Ball tracking](../Saved/FirstBall/Frames/Ball0275.png) |
| Pitch | [First bounce](../Saved/FirstBall/Frames/Ball0304.png) |
| Bat | [Contact and debug data](../Saved/FirstBall/Frames/Ball0316.png) |
| Completion | [Final adjudication](../Saved/FirstBall/Frames/Ball0207.png) |

Outputs under Saved are local and ignored by Git. [Render log](../Saved/Logs/FirstFilm.log). For recapture use UnrealEditor-Cmd.exe with the project path followed by /Game/Maps/L_FirstBall -game -windowed -RenderOffscreen -ResX=1440 -ResY=810 -BallFilm -unattended -nop4 -nosound -abslog=D:\LegacyCricket\Saved\Logs\FirstFilm.log. After exit run Blender in background with --factory-startup --python D:\LegacyCricket\Tools\EncodeFirstBall.py. Recapture replaces the numbered local frames and MP4. The map creation script is only for an absent map.

## Launch and controls

Open D:\LegacyCricket\LegacyCricket.uproject in UE 5.9. Open **Content → Maps → L_FirstBall**, press Play in Selected Viewport and click inside the viewport. The venue appears at BeginPlay. The lab starts automatically. The default L_CricketGround remains the statistical T20. The two maps have separate match controllers.

| Input | Lab behavior |
|---|---|
| Space | Pause or resume |
| Right | Finish the current trial and hold. Press again when held to run one new trial. |
| R | Restart the sequence from trial 1 |
| P | Cycle standard, soft and firm and repeat this trial with the new surface |
| 1 / 2 / 3 / 4 | Main delivery, side-on action, striker or ball tracking |
| C | Next camera |
| V | After release, review the available samples from just before release. V again returns to live state. Playback stops paused at the recorded end. |
| Up / Down | Change replay speed between 1/16 and 1×. Default 1/4×. |

For a full review, use Right to hold a completed trial, then V. Replay never advances the book. Select FirstBallGround in the editor before Play to override speed, run-up, release height, line offset, length, execution spread, arm, ball properties or standard surface parameters. Zero speed, height, run-up and length overrides select the generated values. Changing preset resets this isolated trial.

## Architecture and scope

- ADeliveryBall owns UBallFlightComponent. FDeliveryLab integrates at 480 Hz using a time accumulator. It has no dependency on actor tick rates, scene queries or Chaos. The rendered shell follows the solver. Analytical collision primitives share the pitch and wicket dimensions and blade transform with the scene.
- The default radius is 3.59 cm, circumference about 22.56 cm, mass 0.158 kg. Defaults fall inside [MCC Law 4 men's ball limits](https://www.lords.org/getattachment/MCC/All-Laws/2nd-Edition-of-the-2017-code-2019.pdf?lang=en-US#page=10). Overrides permit experiments outside regulation. Positions, radius and lengths use centimetres, velocity cm/s, gravity 981 cm/s², angular velocity radians/s and time seconds. Multiply metres by 100, divide grams by 1,000 and multiply cm/s by 0.036 for km/h.
- Drag uses a constant coefficient and density, area in square metres and mass in kg. Spin rotates a seam normal and changes pitch slip. Hardness and moisture modify normal restitution. Friction and grass affect tangential impulse and rolling resistance. The plane crossing is split within a step. Sweeps cover the moving blade in local coordinates and the three striker-end stumps. The blade impulse depends on relative motion, impact normal, distance along the blade and shot type. Flight and rolling continue after contact.
- Fictional Rio Oaks bowls to Ari Vale. The trial number seeds execution error, alternates fast and medium intent and varies line and length. The release is anchored to the hand at the end of the accelerating run and stride. Velocity is parameterized independently of the arm rig. The batter observes the ball after a skill-dependent delay and estimates its arrival and length from current position and velocity with error. That decision selects a leave, block or drive. There is no statistical outcome draw.
- FActionProfile maps player identity and attributes to handedness, stride, trigger, bat lift and follow-through. Two reusable articulated proxy rigs transform segments from the sampled poses. The blade has one grip transform for both rendering and collision. Future skeletal IK, stance and action clips, retargeting and reaction animations can replace the rig without altering the scorebook.
- This is a two-player laboratory with one fresh fixture per attempt. A direct wicket impact is treated as bowled under the lab's legal-delivery assumption. A struck ball that settles in the test region without a run is a dot. A successful Record latches once. A ball leaving the region, requiring adjudication or timing out produces no entry. The limits are X below -975 cm, X above 1110 cm or absolute Y above 152 cm. These limits do not represent the boundary rope. The solver makes no fielding or run award beyond them. The lab cannot produce a match result.

## Verification

Baseline ee3c727, clean before edits. Original and modified LegacyCricketEditor Win64 Development builds succeeded with the installed UE 5.9 toolchain. A compile error from importing a conflicting End symbol was corrected with scoped names. Unreal's Python commandlet created Content/Maps/L_FirstBall.umap. The existing map was preserved. No installations, pushes or driver changes. The existing Fab dependency and NVIDIA driver warnings remain.

[Automation JSON](../Saved/VerifiedBallReport/index.json) · [Test log](../Saved/Logs/VerifiedBallTests.log) · [Physical trials](../Saved/FirstBall/Batch.csv)

All 13 tests passed with zero test errors or warnings. The ten previous tests include the 100-seed statistical T20 suite. Mechanics checks units, free fall, drag, surface response and high-speed blade and post sweeps. ControlledTrial checks map presence, release alignment, perception delay, rolling, one dot, the same intent on different pitches and a mirrored 144 km/h release. Batch120 covers full lifecycle, replay reads, scoring isolation, contact and misses.

Each of 120 inputs ran at 30, 60 and 144 Hz supplied time intervals on this build. Final positions, completion times, contact times, bounce X and outcomes matched across those intervals. This is a same-build test of selected fields. Cross-platform determinism and identical rendered frames were not tested.

| Measurement | Observed values |
|---|---|
| Release | Mean 123.38 km/h, range 107.77–138.73. Fast mean 134.79 and medium mean 111.97. |
| First bounce distance from striker wicket | Mean 5.20 m, range 2.58–7.64 m |
| Exit speed | Mean 99.63 km/h, range 81.84–117.34 |
| Mean exit speed by preset | Soft 94.81, standard 99.81, firm 104.28 km/h. Each group has 40 different inputs. |
| Release to contact or passing threshold | Mean 0.55 s, range 0.47–0.66 s |
| Choices | 64 blocks, 48 drives and 8 leaves |
| Contacts and misses | 91 contacts, 21 attempted misses and 8 leaves |
| Adjudication | 31 dots, 1 bowled on trial 25, 88 awaiting fielding. 32 scorebook entries, no duplicates, no timeouts. |

CSV response codes 1–3 denote block, drive and leave. Outcome codes 1–3 denote bowled, dot and fielding needed. Preset codes 0–2 denote standard, soft and firm. All drives made contact in this sample and the only wicket followed a leave. Treat this as a calibration warning. No real-world accuracy study has been performed.

## Performance

After ten warm-up trials the last 110 test cases took 90.293 ms combined, including three update intervals, scorebook checks and CSV preparation. The editor process reported 2,937,823,232 resident bytes at both checkpoints. Tape capacity stayed at 8,000 samples per solver with at most 4,800 steps observed. These two memory samples are a smoke check only. They cannot rule out longer-term leaks.

The rendered profile used UnrealEditor-Cmd -game -RenderOffscreen, NVIDIA RTX 3060 Laptop GPU, 1920 × 1080. An initial run used 72.9% internal resolution. A repeat explicitly set r.ScreenPercentage 100. The [native timing capture](../Saved/Screenshots/WindowsEditor/BallProfile.png) shows a 5.09 ms frame, 2.11 ms game thread, 5.16 ms draw, 1.26 ms RHI and 4.62 ms GPU. Thread times overlap. This is a single stat unit observation, not sustained FPS, a PIE benchmark or packaged-build performance. [Profile log](../Saved/Logs/BallNative.log).

Use stat unit and stat fps in the Unreal console for the timing overlay. The inspected game runs covered automatic repetition to trial four, end-on and tracking cameras and slow replay. Interactive PIE key handling and the side-on and batter cameras were not inspected manually. A short acceptance check is to press Right, wait for the hold, press V and switch through 1–4. Confirm the trial's scorebook count is unchanged on return. P should restart on another surface. R should return to trial 1.

## Limitations and next work

There is no calibrated swing, reverse swing, seam deflection, pitch wear or measured biomechanics. The model uses simplified spherical inertia, a swept expanded box for the blade, approximate posts and a visual wicket tilt. It does not resolve individual bails, body contact, LBW, bat edges in detail, no-ball or wide legality, keeper collection, fielders, running or boundary crossing. The arm and foot proxies are procedural and can intersect. Playback retains the current attempt only. No conventional batting or bowling input is provided.

Mission 005 should extend the physical region into the outfield, add keeper and fielder perception, catches and stops, verify dead-ball and rope contacts, and test more varied timing errors against permitted reference measurements. Keep unsupported events explicit until adjudication is complete.

## Files

- Added Content/Maps/L_FirstBall.umap, Tools/CreateFirstBall.py and Tools/EncodeFirstBall.py.
- Added Source/CricketSimulation/Public/PhysicalDelivery.h and Source/CricketSimulation/Private/PhysicalDelivery.cpp.
- Under Source/LegacyCricket/Private added FirstBall.h, FirstBall.cpp, FirstBallHUD.cpp and Tests/PhysicalTests.cpp. Updated CricketGround.h, CricketGround.cpp, GroundHUD.cpp and Venue.cpp.
- Updated AGENTS.md, Docs/Architecture.md, Docs/GameDesign.md and Docs/Roadmap.md. Added Docs/Mission004.md.
