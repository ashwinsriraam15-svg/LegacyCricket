# Mission 005 — The Live Ball

15 December 2026 · UE 5.9.0 · Win64 Development Editor · starting revision 6a03ce0

## Acceptance and evidence

L_LiveBall autonomously plays physical deliveries through a three-over-per-side fixture. The demonstration seed 19 was selected after batch inspection to show varied events. No event list is fed to gameplay. The first over scored 1, 0, 4, 2, 4, 6 for 17/0. After two overs the Kites were 32/2. The headless fixture ended at 45/2 in 3.0 and 46/1 in 2.5, with 41 attempts. These teams and results are fictional. The rendered film covers the opening over. Blender encoded all 1,004 frames as 1440 × 810 H.264 at 24 fps. The MP4 sample count and 41.834-second duration were verified against the capture log. The separate rendered benchmark reached event 12, including a bowled dismissal. The two-over automation check counts legal balls. Keep the T20 milestone open while reviews can stop play.

- [Unreal level](../Content/Maps/L_LiveBall.umap) · [Rendered over](../Saved/LiveBall/LiveBall.mp4) · [Capture log](../Saved/Logs/LiveFilm.log)
- [Live results](../Saved/LiveBall/Batch.csv) · [Full automation report](../Saved/LiveBallReport/index.json) · [Test log](../Saved/Logs/LiveBallTests.log) · [Statistical batch](../Saved/Scorebook/Batch.csv) · [Isolated lab](../Saved/FirstBall/Batch.csv)
- Local evidence in Saved is ignored by Git. Rerunning the commands replaces generated evidence. The previous maps and startup configuration are unchanged.

### Frame guide

These are original Unreal viewport captures. The sequence changes the sampling interval for the run-up, contact, field play and reset. The 1× label shows the input speed multiplier. The exported clip uses time compression and slow motion.

[Release](../Saved/LiveBall/Frames/Ball0032.png) · [Bat contact](../Saved/LiveBall/Frames/Ball0057.png) · [Pursuit](../Saved/LiveBall/Frames/Ball0080.png) · [Gather](../Saved/LiveBall/Frames/Ball0101.png) · [Crossing](../Saved/LiveBall/Frames/Ball0109.png) · [Return in flight](../Saved/LiveBall/Frames/Ball0131.png) · [At the wicket](../Saved/LiveBall/Frames/Ball0149.png) · [Single posted](../Saved/LiveBall/Frames/Ball0154.png) · [Four](../Saved/LiveBall/Frames/Ball0450.png) · [Six and completed over](../Saved/LiveBall/Frames/Ball1003.png)

## Launch

Open LegacyCricket.uproject, open Content → Maps → L_LiveBall and press Play. Alternatively run these lines from PowerShell after closing any editor that is using the project DLLs for the build.

```powershell
Set-Location D:\LegacyCricket
$Engine = 'C:\Users\Ashwin sriraam\Epic Games\UE_5.9\Engine'
$Project = 'D:\LegacyCricket\LegacyCricket.uproject'
$Editor = "$Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
& "$Engine\Build\BatchFiles\Build.bat" LegacyCricketEditor Win64 Development "-Project=$Project" -WaitMutex -NoHotReloadFromIDE -NoUBTMakefiles -DisableUnity -NoPCH -NoSharedPCH -NoUBA
if ($LASTEXITCODE) { throw 'Build failed' }
& "$Engine\Binaries\Win64\UnrealEditor.exe" $Project /Game/Maps/L_LiveBall -game -windowed -ResX=1920 -ResY=1080 -LiveSeed=19 -NoLiveCoding
```

Space pauses or resumes. Right advances to the next dead ball. V reviews the current recording at 0.35 times the chosen speed, then restores the previous cursor and pause state. V again cancels. Up and Down adjust speed from 0.25× to 4×. R restarts the same fixture. C cycles views. Keys 1–7 select director, ball, interception, running, boundary, wicket and return. The white locator follows the projected ball on distant shots. The official score stays current in replay. On review use R or launch a different seed. There is no invented result or skip.

B cycles the next bowling preference, checked at the next available over start. An ineligible selection falls back to the captain. M moves an available unused batter to the front of the queue on the next delivery. F toggles a deeper cover slot for subsequent setups. Zero means no request. Commands cannot change the current recording. Seed selects the fixture and cycles standard, soft and firm surfaces from seed 1. The default uses a one-over bowling quota. Commands are optional. Keyboard interaction in PIE was not manually verified.

## Physical model

- One recording per delivery. The simulation uses the registered XI, current batters, captain's eligible bowlers, required rate, player profiles and seeded execution noise. The fast statistical outcome source is absent from this path. FScorebook::Record remains the only publication path. A new attempt invalidates the previous pending recording. Book identity, innings, sequence, live state, review and publication flags guard Commit.
- The delivery lab owns run-up, release, bounce and swept blade contact. Live mode extends the measured state through possession, airborne returns, ground friction and a 24-second live resolution cap after contact. The bat, release and flight use 480 Hz steps. Field movement and playback samples use 120 Hz. A shared primary and backup assignment updates at 15 Hz from current position and velocity. This is a coordination signal, without voice or network delay.
- Each registered player has a role, home, acceleration, braking, pace, facing and reach. Keeping, fielding, power, accuracy and catching feed execution. A failed hand contact redirects the ball and delays a retry. A catch requires a bat strike, no intervening grounding, a reachable successful take, control for 130 ms and a permitted dismissal. Catches can be taken off a deflection. The keeper starts at a pace-dependent depth and observes lateral motion before contact.
- Both runners use one call. The estimate considers interception, throwing range, arm, accuracy, both running speeds, pressure and risk. They can decline, turn back or turn again after making ground. Only both crossing their destination crease with a small margin credits a completed run. The exposed runner and crossing flag are resolved when the wicket breaks. Throws have preparation, target choice, release error, velocity, drag, gravity and bounce. A missed return can remain live, be recovered or be rethrown.
- An elliptical boundary tests grounding beyond the rope. A clean aerial bat strike scores six on landing beyond it. Earlier grounding or a non-bat boundary gives four. A return reaching the boundary halts for review. Unresolved plays do not post. Legal bowled, caught, stumped and run-out events flow through the scorer. Wides and front-foot no-balls add penalties. Free hits exclude bowled, caught and stumped. A running batter can still be run out. See the [ICC playing conditions on boundaries](https://images.icc-cricket.com/image/upload/prd/rz8dfczzfiwa0pwzmcs3.pdf#page=31) and [no-balls and free hits](https://images.icc-cricket.com/image/upload/prd/rz8dfczzfiwa0pwzmcs3.pdf#page=36).
- Two reusable sets of 13 procedural rigs retain team colours across innings. One set is visible. The same transforms drive release, bat and ball. Field poses, return, reach, carry, wicket tilt and celebration are presentation approximations. Camera and replay read the tape. The dead-ball reset is accelerated, with a cut between setups for new ends, personnel and field presets. Coordinates always face the striker in positive X.

## Build and regression

The baseline editor build succeeded. A C4458 shadowed speed variable and later C3535/C2440 TObjectPtr deductions were corrected. Float colour constants were made explicit. The first field test sampled at 200 ticks before the accelerating pair had crossed. At 230 ticks the two crossing assertions passed. The first 378-attempt run stopped seven fixtures for overthrow boundaries. Throw reception and run estimates were refined before the expanded runs. The installed Fab / ToolsetRegistry dependency warning remains. No engine or plugin was changed. UE also logged TextureGraph, editor widget registration, editor layout and MCP notices. D3D12 reported NVIDIA driver 546.30 as outdated and disabled async queue batching and 16-bit TSR VALU. The driver was left untouched. Blender 5.3 warned about a future change to ImageStrip.frame_final_duration.

The first [extended offscreen run](../Saved/Logs/LiveExtended.log) overlapped the film process. The optional editor MCP listener failed to bind on port 8000. Gameplay still exited normally and all 41 logged event numbers, non-penalty runs and wicket codes matched the batch for seed 19. A [separate rerun](../Saved/Logs/LiveVerified.log) exited with code 0, no error lines and the same 41 matches. This fixed 10 Hz presentation run tested progression only. The event comparison does not check every card field. The headless replay comparison covers both complete cards.

The final non-unity build succeeded. All 17 tests passed with no per-test warnings, failures or skips. The additional close-keeper test found a stumping at seed 9 with the keeper standing up to medium pace. It checked possession, the ball position at the broken wicket, the exposed stationary batter, eligible delivery, keeper identity and scorebook change. This sweep is separate from the 635 attempts. The default fixture never selects this optional closer position.

Tests preserve the four Genesis cases, four scorebook cases including Autonomous100, two venue cases and three First Ball cases including Batch120. Added Field, Over, Batch and Stumping. Over checks two legal overs, continuous off-ball movement, feasible retrieval, falling throw trajectory, single and bowler rotation, invalid placements, legal manager changes and mid-over rejection. Batch checks duplicate rejection, event identities, non-finite ball positions, replay immutability, wicket evidence and reconstruction of both scorecards. The statistical runner completed 100 matches, 200 innings and 24,024 attempts. The old lab retains its original independent settings.

## Headless physical batch

Seeds 1–24, rotating pitch presets, fixed fictional XIs, varied catching and fielding profiles. Each fixture ran to a result or first review. Counts below exclude the separate controlled cases.

| Measure | Observed |
|---|---|
| Attempts and publication | 635 prepared, 624 posted, 13 fixtures completed, 11 stopped for review |
| Review cause | All 11 were overthrow boundaries. Zero timeouts, invalid states, illegal dismissals, duplicate scores or card mismatches observed |
| Field | 18 eligible catch contacts, 16 catches, 2 drops, 295 keeper takes including throws, 0 other failed reach contacts, 90 throws, 10 crossings of the target overshoot plane |
| Wickets | 22 bowled, 16 caught, 3 direct-hit partner run-outs, 57 stumping attempts with 0 stumpings at default depths |
| Calls | 601 legal, 20 no-balls, 3 wides, one four-bye boundary, zero credited leg-byes |
| Runs | 22 singles and 18 twos for 58 completed running runs credited. 218 fours including byes and 3 sixes, 221/624 boundaries (35.4%). 363 entries with zero non-penalty runs, including wickets |
| Reviews by seed / attempt | 2/19, 5/2, 7/32, 10/1, 11/2, 13/33, 14/21, 15/28, 17/4, 20/3, 22/11 |

### Contact study

The Mission 004 drive aimed at the extrapolated ball with a narrow timing window and a largely fixed face. In live mode a single noisy observation estimates line, speed and length. Reaction delay, technique, timing, foot offset, commitment, face yaw, swing rate and power change the actual swept intersection. Pressure influences choice. Results are descriptive and uncalibrated. Different samples and delivery mixes prevent a controlled before-and-after comparison.

352 contacts on 635 deliveries (55.4%) or 352/573 attempted strokes (61.4%). There were 62 leaves and 221 missed attempts. Contact classifications were 125 middle, 49 mistimed, 60 inside, 63 outside and 55 top. Edge labels are geometric proxies.

| Group | Contact / attempts | Rate |
|---|---|---|
| Block | 43/124 | 34.7% |
| Straight drive | 65/80 | 81.25% |
| Cover drive | 67/110 | 60.9% |
| On-drive | 78/111 | 70.3% |
| Loft | 99/148 | 66.9% |
| Fast / medium | 186/288 · 166/285 | 64.6% · 58.2% |
| Standard / soft / firm | 139/201 · 81/118 · 132/254 | 69.2% · 68.6% · 52.0% |
| Ari Vale 101 / Remy Pine 102 | 115/169 · 42/72 | 68.0% · 58.3% |
| Dev Crest 103 / Kit Alder 104 / Leo Gale 105 | 42/54 · 7/18 · 3/6 | 77.8% · 38.9% · 50.0% |
| Jem Ash 201 / Teo Ford 202 | 60/96 · 40/77 | 62.5% · 51.9% |
| Lex Snow 203 / Ravi Wren 204 | 40/73 · 3/8 | 54.8% · 37.5% |

## Performance and stability

Windows 11, Intel i7-11800H, 16 GB RAM and RTX 3060 Laptop 6 GB, D3D12. UnrealEditor-Cmd -game -RenderOffscreen, 1920 × 1080 at 100% internal resolution. The profiling switch uses 3× playback with additional dead-time compression. The HUD's 1× is the user multiplier. This run used the revised director and default keeper before adding the optional close-keeper test. No PIE, visible standalone or packaged benchmark was run. Film timing is independent.

| Measurement | Result |
|---|---|
| [Wall-clock samples](../Saved/LiveBall/Times.csv) | 5 s warm-up, 7,548 tick intervals in 39.999 s. 188.70 FPS average, 105.76 FPS 1% low computed as 1000 divided by the mean of the slowest 76 intervals in ms |
| Frame intervals | Mean 5.30 ms, median 5.18, p95 6.80, p99 7.90. One frame exceeded 16.67 ms, a 67.36 ms hitch. Cause unconfirmed |
| [Engine CSV](../Saved/Profiling/CSV/Profile(20261215_105554).csv) | Separate 1,800-frame window in the same run, excluding its first 300. Game thread mean / p95 4.82 / 7.31 ms, render 5.35 / 6.60, RHI 2.16 / 2.94, GPU 4.43 / 5.22. Thread times overlap |
| [Native stat overlay](../Saved/Screenshots/WindowsEditor/LiveProfile.png) | 626.12 MB reported VRAM at capture. [Eight device-wide samples](../Saved/LiveBall/Device.csv) ranged from 2,242 to 2,491 MiB including other applications |
| [Process readings](../Saved/Logs/LiveNative.log) | Resident 3,019,833,344 to 3,009,462,272 bytes. Final headless batch 0.355 s including validation, +4,096 bytes resident from trial 30 to end. Short samples cannot rule out long-session leaks |

## Reproduction

Use the PowerShell variables from Launch. Run tests, benchmark and export separately. The optional encoder uses the existing Blender installation, checks the frame count in LiveFilm.log and sequences only Unreal PNGs. The creation commandlet Tools/CreateLiveBall.py is for a missing map only and refuses replacement.

```powershell
$Common = @('-unattended','-nop4','-nosound','-nosplash','-NoLiveCoding','-NoAssetRegistryCache')
& $Editor $Project @Common -NullRHI '-ExecCmds=Automation RunTests LegacyCricket.' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=D:\LegacyCricket\Saved\LiveBallReport' '-abslog=D:\LegacyCricket\Saved\Logs\LiveBallTests.log' -stdout
$Mode = @('/Game/Maps/L_LiveBall','-game','-windowed','-RenderOffscreen')
& $Editor $Project @Mode @Common -ResX=1920 -ResY=1080 -LiveProfile '-ExecCmds=r.ScreenPercentage 100,stat unit,stat fps,csvprofile frames=1800' '-abslog=D:\LegacyCricket\Saved\Logs\LiveNative.log' -stdout
py Tools/LiveResults.py
& $Editor $Project @Mode @Common -ResX=1440 -ResY=810 -benchmark -fps=10 -seconds=490 -LiveSeed=19 '-abslog=D:\LegacyCricket\Saved\Logs\LiveVerified.log' -stdout
& $Editor $Project @Mode @Common -ResX=1440 -ResY=810 -LiveFilm '-abslog=D:\LegacyCricket\Saved\Logs\LiveFilm.log' -stdout
& 'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe' --background --factory-startup -noaudio --python-exit-code 1 --python D:\LegacyCricket\Tools\EncodeLiveBall.py
```

## Limits and Mission 006

- The high boundary rate, low number of singles, few controlled aerial opportunities and lack of keeper fumbles in the default sample need calibration. Motion is procedural. Reach is an analytic envelope with facing and speed limits. The rendered hands, boots, bat grounding and bails are approximate. The runner's longitudinal position represents ground made. Close calls are discrete at 120 Hz. Setup cuts and return poses need work.
- A simplified lateral wide threshold and release heel proxy cover a subset of illegal balls. The pad zone and attempted-shot flag support a provisional leg-bye route. No credited physical leg-bye occurred in this sample. Full LBW, detailed pad and bat order, high deliveries, obstruction, short runs, thrown boundary allowances, additional runs initiated after a throw, broken-wicket remakes and complex rope or airborne relay catches remain open. Missing modeled events may go undetected. Explicit reviews protect detected unsupported cases only.
- Bowling varies pace and medium intent. Spin-specific release, flick, cut, pull and authored signature clips remain deferred. Orders and cover presets are basic. No tactical field legality editor, persisted intervention stream or mid-delivery save. UI controls were compiled, with automated checks at the model boundary. The current-ball replay is not a permanent archive.
- First resolve the 11 review fixtures with throw-time crossing and scorer support. Add grounding and wicket contact traces, direct and assisted run-out checks at both ends and physical leg-bye fixtures. Measure shot speeds, retrieval and running decisions against permitted reference material. Then extend match length, test intervention replay and profile an on-screen build before expanding The Dugout.

## Files

New files under Source/CricketSimulation are Public/LiveBall.h and Private/LiveBall.cpp. Updated Public/PhysicalDelivery.h and Private/PhysicalDelivery.cpp.

Under Source/LegacyCricket/Private added LiveGround.h, LiveGround.cpp and Tests/LiveTests.cpp. Updated CricketGround.h, DemoFixture.h, FirstBall.h and Venue.cpp.

Added Content/Maps/L_LiveBall.umap, Tools/CreateLiveBall.py, Tools/EncodeLiveBall.py, Tools/LiveResults.py and Docs/Mission005.md. Updated AGENTS.md, Docs/Architecture.md, Docs/GameDesign.md and Docs/Roadmap.md. No installs, purchases, external assets, configuration changes, Git commits or pushes.
