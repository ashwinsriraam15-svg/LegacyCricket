# Mission 003 | The Ground

## Launch on Ashwin's workstation

1. Open D:\LegacyCricket\LegacyCricket.uproject with Unreal Engine 5.9. Allow the first shader compilation to finish.
2. The editor startup and game default map are /Game/Maps/L_CricketGround. If an earlier editor session restores a different tab, open Content → Maps → L_CricketGround.
3. Select Play → Selected Viewport and click inside the game viewport. Use Play, not Simulate. The saved actors are the ground generator and player start. The venue, players and score ribbon appear at BeginPlay. The empty edit view is expected.
4. The match starts automatically at one attempt every 2.5 seconds. The displayed period is simulation time between attempts. Extras can repeat an over position. The HUD shows the next pair and bowler while live and retains the last participants at full time.

| Key | Spectator action |
|---|---|
| Space | Pause or resume automatic progression |
| Right arrow | Advance one attempt and stay paused |
| Up / Down | Shorten / lengthen the interval through 5, 2.5, 1, 0.25 and 0.08 seconds |
| C | Cycle camera cuts |
| 1 / 2 | Behind bowler / reverse |
| 3 / 4 | Stadium / square of the pitch |
| 5 / 6 / 7 | Batter / bowler / field |
| R | Start a fresh fixture with a new seed |

## Delivered

The field is centred at the world origin with centimetres as scene units. Default straight and square radii are 73.5 m and 67.5 m. Select CricketGround in the Outliner before Play to edit both radii, surface tint, seat detail and optional additional floodlights. The 22-yard by 10-foot match strip measures 2011.68 × 304.8 cm between wicket planes. Run-offs extend past both wickets. Popping and return offsets are 121.92 and 132.08 cm. The 30-yard fielding guide uses two semicircles of radius 2743.2 cm with parallel tangents. The painted guide does not enforce fielding rules. [ICC crease reference](https://www.icc-cricket.com/news/mens-t20i-match-clause-7-the-creases).

Engine basic meshes and dynamic colours form the turf stripes, central square, scuffs, wickets, rope, stands, pavilion, entrance, screens and fictional signage. The default lighting uses a directional sun, skylight and atmosphere. The optional floodlight setup is a starting point for lighting work. No paid assets or external services are required.

The two fictional XIs share the test fixture. Each registered XI member has a reusable figure with ID, name, batting hand, bowling arm and team colours. Thirteen are active. The ground mirrors the field for left-handed strikers and rotates ends each over. Bat and ball grips and two wicket anchors are available for future attachment work. This is a static between-delivery tableau. There are no run-ups, swings, running animations or synthetic trajectories.

The match controller consumes the existing statistical provider. It keeps one pending decision, commits through FScorebook::Record, switches innings and stops on a result. The HUD reads team, batter, bowler, rate, target and result data from that same book. Recent attempts use w for wide runs, n for no-ball totals, b and lb for byes and leg-byes, and W for a wicket. See [architecture](Architecture.md).

## Build and regression evidence

Mission 002 was present as working-tree changes on top of 3744144. They were retained. Baseline LegacyCricketEditor Win64 Development was up to date. The modified target compiled and linked with UE 5.9.0 and MSVC 14.50.35741. Early build failures identified missing input, world and math includes and a member-name collision. The corrections are project-local. Fab still warns about its undeclared ToolsetRegistry dependency. No plugin or driver changes were made.

The bundled Python commandlet ran Tools/CreateGround.py and logged GROUND_MAP_SAVED. The script refuses to overwrite an existing level. Normal play requires no Python command.

Headless Unreal automation with filter LegacyCricket. passed all 10 tests with zero test warnings and errors. [Results](../Saved/GroundReleaseReport/index.json) and [log](../Saved/Logs/GroundReleaseTests.log) are local. Geometry verifies the saved package and dimension constants. Presentation checks initialization, pause, step, speed clamp, view indices, unique participants, strike, bowler eligibility, score projections and completion against a fresh seeded run. The eight previous tests include the 100-fixture audit and replay batch. No adjudication or AI probability code changed.

## Rendered inspection

The editor executable loaded the default map in offscreen game mode on the local NVIDIA RTX 3060 Laptop GPU. The inspection used 1440 × 810 images, a repeatable seed of 1, automatic starting deliveries, pause and step, camera cuts and accelerated advancement to the chase and result. Ordinary play selects a new seed. The first shader build took several minutes. The engine flagged driver 546.30 as outdated and disabled some optimizations. The driver was left untouched.

The first inspection exposed foreground clipping by the score ribbon, a visible terrain edge and strong backlighting. Follow-up changes reframed the cameras, extended the surroundings, enlarged HUD text and added shadowless fill and assigned forward shading priority to the sun. The [render log](../Saved/Logs/GroundRelease.log) records camera captures and the final count. Local PNGs are under Saved/Screenshots/WindowsEditor and remain ignored by Git.

| Frame | Evidence |
|---|---|
| [End on](../Saved/Screenshots/WindowsEditor/GroundView1.png) and [reverse](../Saved/Screenshots/WindowsEditor/GroundView2.png) | Harbour Kites 6/1 after five legal balls, with both current batters and bowler |
| [Stadium](../Saved/Screenshots/WindowsEditor/GroundView3.png) and [square](../Saved/Screenshots/WindowsEditor/GroundView4.png) | Mowing stripes, stadium tiers, pavilion and sight screens |
| [Batter](../Saved/Screenshots/WindowsEditor/GroundView5.png), [bowler](../Saved/Screenshots/WindowsEditor/GroundView6.png) and [field](../Saved/Screenshots/WindowsEditor/GroundView7.png) | Placeholder figures, crease, equipment and field spread |
| [Chase](../Saved/Screenshots/WindowsEditor/GroundView8.png) | Ember Owls 17/0 after two overs, target 152, required rate 7.50 |
| [Full time](../Saved/Screenshots/WindowsEditor/GroundView9.png) | Ember Owls 141/6 after 20 overs, Harbour Kites won by 10 runs |

The rendered check logged 22 figures, 13 active, seven angles and 257 events to completion. For a repeat capture use the project with UnrealEditor-Cmd.exe -game -windowed -RenderOffscreen -ResX=1440 -ResY=810 -GroundCheck -unattended -nosound -nop4. GroundCheck overwrites these nine local images and exits the test process. Do not set this flag for interactive play.

An interactive PIE keyboard session was not exercised. For a quick acceptance check press Space to freeze the count, Right to advance one attempt, then 3 and 5 to switch views without changing the score. Resume with Space, press Up three times and watch the chase. Press R to confirm a fresh innings. Optional floodlights, alternate venue dimensions and all scalability presets were not visually tested.

## Performance and limits

Geometry is grouped by mesh and material using instanced components. Player actors are pooled across deliveries and restarts. A timer drives progression independent of render ticks. Camera changes reposition one lens. The HUD draws each frame. Ray tracing, virtual shadow maps, distance fields, Lumen GI and reflections are disabled in the project defaults. For slower hardware try disabling Detailed Seats and reducing Engine Scalability Settings → Shadows. Use the console commands stat unit and stat fps to observe time and rate. Record resolution, scalability and hardware separately for PIE and packaged builds before making performance claims. No 1080p benchmark or packaged build is claimed.

## File inventory for this mission

- Added Content/Maps/L_CricketGround.umap and Tools/CreateGround.py.
- Added Source/LegacyCricket/Private/CricketGround.h, CricketGround.cpp, Venue.cpp, GroundHUD.cpp, Spectator.h, DemoFixture.h and Tests/GroundTests.cpp in that private source tree.
- Updated Config/DefaultEngine.ini, Source/LegacyCricket/LegacyCricket.Build.cs, Source/CricketSimulation/Public/Scorebook.h and Source/LegacyCricket/Private/Tests/ScorebookTests.cpp. The profile gained a bowling-arm field. Fictional fixture construction moved into the shared header.
- Updated AGENTS.md, Docs/Architecture.md, Docs/GameDesign.md and Docs/Roadmap.md. Added Docs/Mission003.md.

## Mission 004 | First Ball

Define release position, time, velocity and spin independently of the spectator clock. Use the grip and wicket transforms to calibrate contact. Validate fixed-step flight and bounce against permitted reference data. Then publish timed samples to the camera and animation interfaces and adjudicate once through the existing scorebook. Keep statistical replay available as a comparison.
