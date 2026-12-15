# Mission 007 — The Human Player

Unreal 5.9.0 · LegacyCricketEditor Win64 Development · Windows · starting revision e6f43b8

[Watch the Unreal footage](../Saved/Human/HumanReel/HumanPlayer.mp4) · [See the test results](../Saved/AthleteReport/index.json)

The playable skeletal prototype passed its regression and sampled alignment checks. Visual acceptance is partial. The characters remain stylized, with visible joint and locomotion defects.

## Launch and scope

Open D:\LegacyCricket\LegacyCricket.uproject, open Content → Maps → L_HumanPlayer and press Play. Use a separate game window for the closest match to the tested environment. PowerShell launch from the project root follows.

```powershell
Set-Location D:\LegacyCricket
$Project = (Resolve-Path .\LegacyCricket.uproject).Path
$Engine = 'C:\Users\Ashwin sriraam\Epic Games\UE_5.9\Engine'
$Cmd = "$Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
& $Cmd $Project /Game/Maps/L_HumanPlayer -game -windowed -ForceRes -ResX=1920 -ResY=1080 -NoLiveCoding -LiveSeed=1 -MatchOvers=20
```

Use -MatchOvers=3 for a short fixture. L_FullMatch retains its original presentation unless launched with -Humans. No manual shot or delivery controls. The standard tactical keys B, M and F remain. In the new level, 1 selects the broadcast director, 2 bowler tracking, 3 side-on bowling, 4 batting, 5 equipment, 6 fielding and 7 the bowler face. C cycles views, G toggles the joint and blade overlay with timing, Space pauses, Right steps a delivery, V reviews the current recording, Up and Down adjust playback, R restarts and Tab opens the cards. Close-up cameras are designed for the respective action window. PIE keyboard interaction has not been manually verified.

## Characters

Fictional Sam Briar and Jem Ash appear in the opening matchup. Their appearances are original game variants, with no real-player likeness claim. [Source inventory and reference workflow](HumanAssets.md). The four previous maps contain no usable production human character. The installed template resources include simple Manny and Quinn, with Control Rig tooling available. The earlier editor mesh probe found just joint1. The project has no prepared MetaHuman, performance capture or cricket-specific motion library. This pass uses the small CC0 MakeHuman head source with a Blender-authored body and kit. There were no installations, purchases, paid APIs or footage downloads.

Three FBX imports share SK_Field_Skeleton, with 17 bones including the root and Willow. The saved Fielder, Batter and Keeper meshes contain skinned surfaces, overlapping garment panels, tapered weighted joint transitions, boots and distinct hands. The batter carries a helmet, grille, padded gloves, leg guards and a bat. Keeper pads and larger gloves are part of the keeper variant. Gear is replaceable at the role mesh and generator level. Parts follow weighted bones, without independently swappable inventory items or articulated finger joints.

| Mesh | Near triangles | Reduced triangles |
| --- | ---: | ---: |
| SK_Field | 21,748 | 5,436 |
| SK_Bat | 27,804 | 6,950 |
| SK_Keeper | 26,100 | 6,523 |

M_Kit exposes base colour, roughness and metallic response. The variants have separate skin, lip, eye, hair, fabric, trim and equipment regions. No new sampled textures, cloth simulation or strand hair. This adds zero dedicated character texture maps. Existing stadium resources and the shared number font are excluded. The existing venue lights and cast shadows remain. There is no subsurface skin solution or facial animation.

## Movement and customization

AAthlete uses a poseable mesh and solves two-link arms and legs from sampled endpoints. Each frame recomputes the pose from the tape. Aim, ball release, blade, contact and running come from the same recorded inputs used by Mission 006. Camera selection, LOD and cosmetic choices have no scoring authority. The old analysis rigs are still available. Projection of the equipment is approximate at the surface even when bone pivots align.

- FPlayerAppearanceProfile maps identity to team colours, shirt number, build, height scale, face width, skin, hair and cadence. No ability field is changed. The action plan remains authoritative for handedness and release. FSignatureMotion reserves future stance, footwork, backlift, trigger, stride, rhythm, action, release, celebration and idle controls. Most are extension fields. Facial hair and hairstyle options need more geometry.
- Bowling reads the accelerating path, gather, wind-up, delivery hand and follow-through. A planted leading foot blends into the stride. Field motion returns the player to the starting area. A mirrored branch uses the plan's bowling arm. This is a generic action with approximate locomotion and a shared release path for the existing bowling types.
- Guard, step, block, straight and cover use the recorded grip, blade angle, face and foot timing. The hands use distinct grip targets. Loft, leave and on-drive use provisional variations. The bat is 85 cm from pivot to toe with blade centre 54 cm below the grip. The existing ball actor follows the delivery sample up to impact and the field tape thereafter.
- Running, turning, chase, pickup, keeper crouch, attempted catch, transfer, throw follow-through, celebration and reset use foot, velocity, reach, possession and previous throw information. A failed take has no secure hold. Sliding, sudden direction changes, compressed resets and contact clipping are possible. Deliberate dives, independent hand closure, distinct drop reactions, planted gait cycles and full-body retargeting remain open.
- The two XIs use the existing 26-slot pool, 13 visible at once. Active participants and nearby players use detailed meshes. Other fielders beyond 14.5 m use reduced geometry with a roughly 30 Hz pose budget on the simulation clock. The solver still uses its original fixed steps.


## Engineering findings

The unmodified baseline built first. The first Blender run wrote the FBX and blend files, though sandboxed thumbnail and extension caches failed. The later Blender run completed outside the sandbox. The first material creation stopped under NullRHI. Rendering-enabled import compiled the material. FBX packages initially referenced unsaved skeletons. Those generated meshes were archived locally before explicitly saving a common skeleton and verifying reload. The import logged a memory budget estimate warning during reduction. M_Kit and all three role assets subsequently loaded from disk.

The intermediate C++ build failed with C2027, C2737, C3536 and C2064 around incomplete skinned asset access and C4459 from a global name collision. Added the required header, narrowed the namespace import and corrected C4305 literal types. Baseline and revised builds used the project editor target with -WaitMutex -NoHotReloadFromIDE -NoUBTMakefiles -DisableUnity -NoPCH -NoSharedPCH -NoUBA. Installed toolset, MCP, editor widget and driver diagnostics are separate from test results. No engine files or drivers were edited.

The [initial preview](../Saved/Human/Try1/Frames/Ball0013.png) exposed protruding eyes. The [second preview](../Saved/Human/Try2/Frames/Ball0006.png) uses recessed eyes and revised brows. Other fixes include uncrossing the stance, using the release sample for the held orb and measuring Willow relative to the complete reference chain. The initial 76.37 cm reported blade error came from using a parent-relative bind rotation in a world-space comparison. The [corrected preview log](../Saved/Human/Try2/Sync.csv) measures the blade centre on the first delivery.

The [first short audit](../Saved/Human/HumanShort/Sync.csv) found up to 16.47 cm at keeper collection. The [first full audit](../Saved/Human/HumanT20/Sync.csv) reached 25.30 cm there and 23.46 cm on pickups. This was consistent with clamping the arm from a fixed shoulder, especially low or off-axis. A bounded pelvis adjustment now shares that reach. The first audit sampled nearest field ticks, sometimes up to 4.17 ms early. The final adapter selects completed field frames and the audit steps onto transition times. Near-equal floating-point timestamps also produced repeated diagnostic lines for two short-match contacts and nine full-match contact/pass checks. Exact checkpoint comparisons now separate samples from score publication. No duplicate ledger rows occurred.

## Verification method

Preserved baseline CSVs in Saved/Human/Baseline before automation. [Targeted automation](../Saved/HumanTarget/index.json) passed Human.Kit and Human.Motion before the larger run. Kit verifies asset loading, shared skeleton, joint availability, LOD configuration and team colours. Motion exercises an actual world actor, delivery preparation, foot height, release, grip, appearance change, seek, single publication and rejection of a repeated commit. Sampling before contact and seeking back at 30, 60 and 144 Hz checks the endpoint, without measuring continuous foot drift.

Use -FullFilm -HumanAudit -HumanRun=UniqueTag and -MatchOvers=3 or 20 to record checkpoints and the event ledger in Saved/Human/UniqueTag. This accelerated render uses sparse playback with event stops. Each selected frame poses the complete active XI and two batters. The video run instead captures highlights. Timing instrumentation compares cursor time with the simulation sample timestamp, without measuring display latency. Plant is an authored marker 85 ms before release with a shoe pivot 8 cm above the ground plane. It tests vertical alignment only. Grounding is the longitudinal and vertical toe error for sampled runs with nonzero extension. A physical boot pressure trace and an independent marker for all foot contacts are unavailable.

Acceptance goals for this prototype are ≤1 cm for release, blade centre, palm grip targets, shoe height and grounding, ≤5 cm for the two-hand collection midpoint or throw palm and ≤8.34 ms for each checkpoint. The small grip and blade errors partly reflect the direct pose constraint. They do not certify individual fingers, skin contact, collision surface clearance, force or human biomechanics.


## Regression results

The [final automation index](../Saved/AthleteReport/index.json) and [log](../Saved/Logs/AthleteReport.log) show all 23 tests successful with zero errors, skips or per-test warnings. The preserved 21 include all 11 original overthrows, physical lab checks at 30/60/144 Hz and the original four scoring tests. The full physical batch ran 5 / 10 / 100 fixtures cumulatively at 1,187 / 2,317 / 22,080 events. The 100 took 10.435 seconds with no reported failures. The live batch completed 24 three-over games in 854 attempts with no reviews. The separate 100-match statistical run had unchanged results.

SHA-256 comparisons were equal for FullMatch/Events.csv, Match01.csv, OriginalCases.csv and Summary.csv, and for each Batch.csv under Scorebook, FirstBall and LiveBall. The physical batch still has 53 defences, 44 successful chases and three ties. No simulation files were edited.

The [final short match](../Saved/Human/HumanThree/Rendered.csv) took 36 attempts. The chase finished 18/0 against 17/1. Its [measurements](../Saved/Human/HumanThree/Sync.csv) show 36 releases, 23 hits and 13 misses. Maximum collection residual was 0.0000 cm at recorded precision for field pickups and 0.2432 cm for keeper takes. The maximum observed throw palm residual was 2.7751 cm.


## Full-match synchronization

The [first revised T20](../Saved/Human/T20Final/Sync.csv) still missed the 5 cm pickup target on event 8 at 5.3771 cm. In addition, the [side view](../Saved/Human/HumanFilm/Frames/Ball0101.png) exposed leg extension during the stride that a ground-height check alone could not detect. The final version allows a slightly deeper and longer hip shift at the limits of reach, limits the horizontal distance to each shoe through the stride and absorbs the plant with the pelvis. Human.Motion measured both legs across 73 sample times at 120 Hz around the first release. Maximum height-normalized hip-to-knee plus knee-to-shoe length was 88.000 cm against a limit of 88.1. This is a segment length check. Horizontal sliding during the stride remains possible.

The [final offscreen T20](../Saved/Human/HumanMatch/Rendered.csv) in L_HumanPlayer produced the same 202 ledger rows, including identities, calls, wickets and running totals, as the [preserved Mission 006 export](../Saved/Human/Baseline/FullMatch/Rendered.csv). Ember Owls made 171/1 in 20 overs. Harbour Kites made 100 all out in 12.2. Ember won by 71 runs. [Scorecard](../Saved/FullMatch/Scorecard.md) · [Audit log](../Saved/Logs/HumanMatch.log) · [Raw checkpoint rows](../Saved/Human/HumanMatch/Sync.csv).

| Sample | Count | Maximum error, cm | Maximum absolute timing difference, ms |
| --- | ---: | ---: | ---: |
| Front shoe height | 202 | 0.0006 | 0 |
| Release palm to orb | 202 | 0.0000 | 0 |
| Blade centre at hit | 138 | 0.0001 | 0 |
| Blade centre at miss/pass | 64 | 0.0001 | 0 |
| Two palm targets | 404 | 0.0001 | 0 |
| Bat toe at extension | 425 | 0.0000 | 6.25 |
| Field pickup | 106 | 2.9936 | 0 |
| Keeper first hold | 98 | 2.3989 | 0 |
| Airborne field take excluding keeper | 2 | 0.0000 | 0 |
| Catch confirmation | 6 | 0.0000 | 0 |
| Throwing palm | 63 | 3.5598 | 0 |

All sampled checkpoints met the stated tolerances. Zeros are at export precision. Throw measurements are taken once on the discrete release frame. The earlier diagnostic also recorded some adjacent times from the same field tick. Counts are samples and can overlap across categories. The audit seeks directly to release and impact. These measurements do not establish latency for an arbitrary display refresh or a full-speed frame that skips the exact instant.

Run py Tools/CheckHuman.py HumanThree HumanMatch from the project directory to reproduce the summaries. Use py Tools/VerifyFullMatch.py for the preserved Mission 006 evidence.


## Performance method

Native visible windowed UnrealEditor-Cmd -game, -ForceRes -ResX=1920 -ResY=1080, D3D12, r.ScreenPercentage 100 and motion blur disabled on the RTX 3060 Laptop GPU, i7-11800H and 16 GB RAM. The NVIDIA 546.30 driver produced warnings that batched async command lists and 16-bit TSR were disabled. No driver settings changed. Runs used -FullProfile, -HumanCount=1, 2 or 13 individually, named -HumanRun folders, 3× playback, five seconds warm-up and no frame export during measurement. Each run ends with a screenshot. The single-player sample shows the bowler. The two-player sample adds the striker. Both keep the same environment and allocated pools. They are short visibility tests. The 13-player run is the representative gameplay sample.

Frame rate is 1,000 divided by mean frame time. The 1% low uses the slowest rounded-up 1% of intervals. CSV profiling began at startup, with the first 300 frames excluded from the engine counter summaries. Engine windows cover 1,200 frames for one and two players and 3,600 frames for thirteen, so their times differ from the steady frame timing window. CPU threads and GPU work overlap. Pose cost is mean game-thread wall time inside the instrumented player presentation section across Present calls, excluding render skinning. Process physical memory is sampled at start and finish. Local GPU memory is the engine counter, without isolating character allocation.

[One-player log](../Saved/Logs/HumanBench1.log) · [Two-player log](../Saved/Logs/HumanBench2.log) · [Full pool log](../Saved/Logs/HumanBench13.log) · [Native screenshot](../Saved/Human/HumanBench13/HumanProfile13.png). Use py Tools/CheckHuman.py HumanBench1 HumanBench2 HumanBench13 with the retained Times.csv and Profile.csv files.


The log confirms quality level 3 for view distance, anti-aliasing, shadows, post and textures. The pool reported 44 actors, 182 components and 26 rigs.

| Visible players | Intervals | FPS | 1% low | Median / p95 / p99 ms | Max ms | Frames > 16.67 / 33.33 / 50 ms |
| --- | ---: | ---: | ---: | --- | ---: | --- |
| 1 | 2,652 | 204.06 | 137.77 | 4.89 / 5.43 / 5.77 | 31.72 | 1 / 0 / 0 |
| 2 | 2,668 | 205.18 | 138.03 | 4.77 / 5.80 / 6.16 | 26.42 | 1 / 0 / 0 |
| 13 | 12,802 | 182.89 | 124.21 | 5.44 / 6.45 / 6.93 | 63.35 | 2 / 1 / 1 |

| Visible | Game / render / RHI / GPU mean ms | Pose µs | Process bytes start → end | Peak local MB |
| --- | --- | ---: | --- | ---: |
| 1 | 2.03 / 4.84 / 1.52 / 4.32 | 40.8 | 3,079,159,808 → 3,057,545,216 | 644.88 |
| 2 | 2.15 / 4.84 / 1.75 / 4.31 | 62.5 | 3,082,502,144 → 3,051,778,048 | 645.00 |
| 13 | 2.34 / 4.95 / 2.29 / 4.42 | 129.0 | 3,109,109,760 → 3,090,358,272 | 645.25 |

The short runs covered about 13 seconds and four events each. The representative run covered 69.997 seconds and 19 events. Versus [Mission 006](Mission006.md) at 195.47 FPS and 105.43 low, average throughput fell about 6.4% and the low improved. This is a single run per configuration. The render and GPU means stayed close to the earlier 4.97 and 4.29 ms. A small difference between one and two players is within ordinary run variation. No sustained memory growth was observed between endpoints. The benchmark does not establish packaged, PIE or full-match performance.

The [13-player timing file](../Saved/Human/HumanBench13/Times.csv) shows 63.35 ms around 15.23 seconds into measurement and 27.43 ms at 57.98 seconds. The former coincides with the CSV capture ending and Unreal dumping asynchronous loading diagnostics. The latter has no confirmed cause. Keep the original timings intact, including both spikes.


A [second 13-player run](../Saved/Human/HumanControl/Times.csv) omitted the engine CSV profiler command while retaining the lightweight timer, display stats and [log](../Saved/Logs/HumanControl.log). Over 69.997 seconds and 19 posted events, 14,001 intervals yielded 200.02 FPS, 147.09 FPS 1% low, 4.95 ms median, 5.74 ms p95, 6.29 ms p99 and 30.37 ms maximum. One frame exceeded 16.67 ms and none exceeded 33.33 ms. Pose time averaged 127.0 µs. Process memory went from 3,132,018,688 to 3,109,613,568 bytes. This supports investigating profiler overhead. A single comparison cannot establish causation or rule out other hitches.

## Unreal evidence

[Playable level](../Content/Maps/L_HumanPlayer.umap) · [Gameplay highlights](../Saved/Human/HumanReel/HumanPlayer.mp4) · [Capture log](../Saved/Logs/HumanReel.log) · [Ledger](../Saved/Human/HumanReel/Rendered.csv)

[Face and hair](../Saved/Human/HumanReel/Frames/Ball0005.png) · [Run-up](../Saved/Human/HumanReel/Frames/Ball0032.png) · [Gather](../Saved/Human/HumanReel/Frames/Ball0094.png) · [Stride](../Saved/Human/HumanReel/Frames/Ball0101.png) · [Side-on release](../Saved/Human/HumanReel/Frames/Ball0111.png) · [Follow-through](../Saved/Human/HumanReel/Frames/Ball0120.png) · [Straight contact](../Saved/Human/HumanReel/Frames/Ball0145.png) · [Gloves and blade](../Saved/Human/HumanReel/Frames/Ball0327.png) · [Running](../Saved/Human/HumanReel/Frames/Ball0402.png) · [Guard](../Saved/Human/HumanReel/Frames/Ball0506.png) · [Block attempt](../Saved/Human/HumanReel/Frames/Ball0610.png) · [Keeper crouch](../Saved/Human/HumanReel/Frames/Ball0637.png) · [Collection](../Saved/Human/HumanReel/Frames/Ball0641.png) · [Broadcast](../Saved/Human/HumanReel/Frames/Ball0692.png) · [Cover contact](../Saved/Human/HumanReel/Frames/Ball0784.png) · [Cover follow-through](../Saved/Human/HumanReel/Frames/Ball0797.png) · [Chase](../Saved/Human/HumanReel/Frames/Ball0821.png) · [Pickup](../Saved/Human/HumanReel/Frames/Ball0841.png) · [Keeper return](../Saved/Human/HumanReel/Frames/Ball0870.png)

Compare the [Mission 006 proxy](../Saved/FullMatch/Frames/Ball0060.png) against the [new skeletal striker](../Saved/Human/HumanReel/Frames/Ball0145.png). The skinned player has a face, individual shoes and gloves, padded shins, a grille and a shirt that follows the torso. The current style still reads as a stylized game athlete. There is no photorealism claim.

[Run-out celebration](../Saved/Human/HumanReel/Frames/Ball1087.png) · [Chase](../Saved/Human/HumanReel/Frames/Ball1215.png) · [Final card](../Saved/Human/HumanReel/Frames/Ball1442.png)

The H.264 file is 1440 × 810, 24 fps, 1,443 frames and 60.125 seconds. Tools/CheckHuman.py confirmed the frame count and duration against the capture log, and matched all 202 film ledger rows against the saved baseline. Blender 5.3 warned that ImageStrip.frame_final_duration is deprecated for a future release.

Unreal captured the selected physical events 1, 2, 4, 8, 28 and 128 of seed 1 in order, with the remaining deliveries advanced between highlights. The 10 ms increments near release and impact correspond to roughly 0.24× playback at 24 fps. Other sections use variable time compression. Camera cuts are presentation decisions. They cannot change scoring. The fourth event is a real missed defensive attempt. The recorded clip uses Unreal-rendered PNGs, without generated concept art or a Blender substitute for gameplay.

To reproduce, preserve existing captures before using -FullFilm -RenderOffscreen -ResX=1440 -ResY=810 -HumanRun=HumanReel and -abslog=D:/LegacyCricket/Saved/Logs/HumanReel.log with the game command above. Omit the old resolution switches. In Blender background mode use -P Tools/EncodeHuman.py, then py Tools/CheckHuman.py HumanReel. The local evidence lives under ignored Saved paths.

## Files and remaining work

- Added Content/Maps/L_HumanPlayer.umap and Content/Athletes assets M_Kit, SK_Field_Skeleton, SK_Field, SK_Bat and SK_Keeper.
- Added Source/LegacyCricket/Private/Athlete.h, Athlete.cpp and Tests/HumanTests.cpp. Updated LiveGround.h, LiveGround.cpp and PlayerMotion.h in the same module.
- Added Tools/Athlete.py, ImportAthlete.py, CreateHuman.py, EncodeHuman.py and CheckHuman.py.
- Added Docs/HumanAssets.md and Docs/Mission007.md. Updated AGENTS.md, Docs/Architecture.md, Docs/GameDesign.md and Docs/Roadmap.md.
- The four existing levels, Config and CricketSimulation are unchanged. No automatic commit or push.

**Visual acceptance is partial.** The opening batter and bowler have different appearances but share one basic face and a limited body plan. The eyes are static, the hairline is stepped and a seam can show at the neck. Some glove, elbow and torso intersections are visible during follow-through. Hard kit edges, deep abrupt squats, changing arm lengths, turning and sliding remain visible. Throws use a simplified lift and follow-through constrained by the existing chest-height handoff. There is no measured elite bowling action, full hand rig, facial rig, individual gait library, production cloth or audited motion capture. The local templates did not supply those cricket performances. The reusable prototype supports an initial visual pass, with further character artistry and biomechanical validation required.

**Recommended Mission 008** — refine one permitted reference action with a twist chain, articulated hands, stable per-foot plant intervals, full-body weight transfer, retargetable clips and better eyelids, hair and skin. Measure motion between checkpoints as well as at them. Keep the unsupported shots and unusual dismissals explicit. Preserve the Mission 006 backlog of low middle-over scoring, scarce singles and sixes, high run-outs and overthrow boundaries, advanced swing, seam and spin, rare dismissals and hitches. No outcomes should be changed to ease animation.
