# Mission 006 — The Complete Match

15 December 2026 · Unreal 5.9.0 · LegacyCricketEditor Win64 Development · starting revision 9539b56

## Result and evidence

The fictional league completed 100 physical T20s with no unresolved deliveries. Scoring distributions and human motion need further work. The default fixture, seed 1, reached 171/1 in 20 overs for the Ember Owls and 100 all out in 12.2 for the Harbour Kites. The Owls won by 71 runs after winning the toss and batting. All 202 rendered event records matched the headless export on the compared fields.

[Level](../Content/Maps/L_FullMatch.umap) · [Unreal highlights](../Saved/FullMatch/FullMatch.mp4) · [Scorecard](../Saved/FullMatch/Scorecard.md) · [Physical history](../Saved/FullMatch/Match01.csv) · [Rendered ledger](../Saved/FullMatch/Rendered.csv)

## Launch

Open D:\LegacyCricket\LegacyCricket.uproject in Unreal. Open Content → Maps → L_FullMatch and press Play. The game starts automatically with no manual controls for batting, bowling or fielding. Alternatively use PowerShell.

```powershell
Set-Location D:\LegacyCricket
$Project = 'D:\LegacyCricket\LegacyCricket.uproject'
$Engine = 'C:\Users\Ashwin sriraam\Epic Games\UE_5.9\Engine'
$Cmd = "$Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
& "$Engine\Binaries\Win64\UnrealEditor.exe" $Project /Game/Maps/L_FullMatch -game -windowed -ResX=1920 -ResY=1080 -LiveSeed=1 -MatchOvers=20 -NoLiveCoding
```

Space pauses or resumes. Right steps to the next dead ball. V reviews the current recording at 0.35 times the user speed up to the viewing point. V again cancels. C or 1–7 changes view. Up and Down adjust playback between 0.25× and 32×. Dead-time return is compressed. R restarts the seed. Tab shows both cards. A review stops play without an invented score.

B cycles a preference for the next available over. M cycles unused batters for promotion at the next setup. F requests protection in depth or returns control to the captain. Illegal bowling requests revert to the captain. No instruction changes a delivery already being shown. Keyboard interaction in PIE has not been manually verified.

## Reproducing the 11 reviews

The [Mission 005 archive](../Saved/FullMatch/Original005.csv) had 11 reviews among 635 attempts. Each ball was struck, gathered and thrown towards a wicket before escaping to the rope. The old solver treated every thrown boundary as unresolved. It did not retain crossing at release or distinguish an overthrow from a batting boundary in the event.

The [paired replay](../Saved/FullMatch/OriginalCases.csv) ran both rules versions from each opening ball. The decisions agreed up to each failure. The original version rejected publication at the same rope time as the corrected version's award. Seed/attempt pairs were 2/19, 5/2, 7/32, 10/1, 11/2, 13/33, 14/21, 15/28, 17/4, 20/3 and 22/11. In all eleven cases no run had been completed and the batters had not crossed at release. Each resulted in four to the striker and bowler without a batting four. Separate cases test one completed run with and without crossing. The CSV records thrower, release time, runs and crossing at release, boundary time, completed runs then and attribution.

A development change exposed unspecified evaluation order when two RNG calls shared an expression. The first length of seed 2 drifted from 303.51 to 367.96 cm. Explicitly sequenced draws restored the original stream and all eleven tests. Cross-platform bitwise determinism remains unverified.

## Laws audit and scope

Basis for this fictional competition is the [MCC Laws](https://www.lords.org/mcc/about-the-laws-of-cricket), 2017 Code, fourth edition effective 1 October 2026, [MCC changes](https://www.lords.org/getattachment/f3fb1bc7-e14b-4cee-af67-6dd96f1d8cac/Changes-to-Laws-for-2026-edition.pdf#page=3) and [ICC playing conditions](https://www.icc-cricket.com/about/cricket/rules-and-regulations/playing-conditions), specifically the [October 2026 men's T20I conditions](https://images.icc-cricket.com/image/upload/prd/bsxcho7ufe2pjban0wjp.pdf). See clauses 13–18 for innings, results and runs, 19.7–19.8 for boundaries, 20–23 for dead ball and extras, 27–28 for fielders and 29–39 for wickets. ECode version 1 preserves the original fixture for reproduction. Version 2 selects October 2026 adjudication for new physical matches. Preserve the competition code with its seed and settings. No historical LPL regulations or results are inferred.

| Status | Coverage |
| --- | --- |
| Supported in regulation play | Two innings, six legal balls per over, wides and no-balls outside the count, penalty and run attribution, free hit carried through illegal balls, restricted dismissals, replacements, end changes, chase including penalty wins, all out, defence and ties that stand. Four overs maximum per bowler in 20, no consecutive overs. |
| Supported for modeled boundaries | Bat fours and sixes. Ordinary misfield uses the greater of allowance and earned runs including a crossed run in progress at the boundary. A directed overthrow adds four to completed runs plus any crossed run at release, with penalties accounted separately. Running after release cannot inflate that award. |
| Supported for modeled wickets | Bowled, controlled catches, direct and assisted run-outs, keeper stumpings subject to dismissal eligibility and running state. Both batters accelerate, turn and can retreat. Grounding tracks the extended bat beyond the line. An incomplete leg earns nothing. Wicket contact and the runner's ground determine the decision. |
| Partial | Release heel proxy, lateral and height rules, byes, attempted-shot leg-byes, dead-ball detection, short runs and close grounding. LBW uses known bounce, impact line, pad before bat and projected pre-pad path. Hit wicket has scoring and eligibility support only. A missed physical trigger can go undetected. |
| Partial | Overs configurable from 1 to 20 with simplified proportional phases and ceiling quota. Standard field checks include two outside the circle in the first six overs then five, leg-side and behind-square limits, pitch exclusion and retained free-hit field plan with unchanged striker. |
| Outside this version | ICC Super Over procedure, DLS, full reduced-game tables, intentional short runs, detailed dives, re-breaking wickets, obstruction, complex airborne boundary relays, rare appeals and DRS. Detected unsupported play stops for review. |

## How the match runs

The captain selects from a registered squad with a reserve bowling option. The toss, batting promotions, opening and later rotations use the fixture and match state. Legal options are ranked using accuracy, workload, performance, matchup and phase. Field plans and chase pressure influence intent. The event history includes tactical context. No statistical outcome provider or reference totals enter the physical loop.

Fast, medium and initial spin plans vary release, pace, line and length with fatigue, accuracy and intended role. Spin uses handed angular velocity and pitch slip. Advanced swing, seam and spin flight remain open. Batters use technique, concentration, gaps, risk and a delayed post-bounce observation to adjust the moving blade. Edge classifications approximate contact geometry. The simulation resolves blade and ball at 480 Hz, field movement at 120 Hz and lead and backup assignments at 15 Hz. Reach, acceleration, reactions, control delay, deflections, throw flight and secondary recovery constrain the field. Deliberate multi-player relay planning remains open.

Playback consumes recorded samples. Camera, speed and review operate on the viewing cursor. Dead-ball publication passes through Commit and the lineup-aware scorebook once. This separates rendering from result generation. Human instructions affect upcoming decisions only.

## Build, failures and acceptance

Baseline and final non-unity LegacyCricketEditor Win64 Development builds succeeded on UE 5.9.0. An intermediate C2664/C2088 formatting error was fixed with a literal format string. The installed Fab/ToolsetRegistry warning remains. Editor startup diagnostics included TextureGraph, MCP, widgets/layout and the older NVIDIA 546.30 driver. Unreal disabled async batching and 16-bit TSR. Blender 5.3 warned about future frame_final_duration deprecation. No driver, dependency or engine changes were made.

- [First run](../Saved/FullMatch/Initial.csv) timed out at seed/attempt 1/66, 7/60, 23/8, 35/95, 40/99, 45/79, 63/35, 73/44 and 88/48. The 0.985 boundary ellipse could leave a stopped ball over 100 cm out of reach. Moving the target to 0.996 and checking inbound position cleared these failures without extending the time cap. The mechanism was not separately proven for each seed.
- [Second run](../Saved/FullMatch/Second.csv) rejected a stumping with one completed run at 20/81 and 34/220. Diagnostic reruns led to a zero-run and no-prior-retreat condition.
- [Third run](../Saved/FullMatch/Third.csv) completed but [spin contact](../Saved/FullMatch/BeforeTurn.csv) was only 27.65%. The delayed read was then refined. All seeds remained in the final run.

[Automation report](../Saved/FullReport/index.json) and [log](../Saved/Logs/FullTests.log) show 21 successes, zero failures, skips or per-test warnings. All 17 prior cases and Complete.Laws, Original, T20 and Skeletal passed. Legacy three-over testing completed 24 matches in 854 attempts without review. The separate statistical regression completed 100 matches, 200 innings and 24,024 attempts with unchanged output.

| Final physical batch | Observed |
| --- | --- |
| Cumulative 5 / 10 / 100 matches | 1,187 / 2,317 / 22,080 events, full batch test 13.827 s |
| Counts | 21,547 legal, 423 wides, 110 no-balls, four leg-bye runs, zero byes |
| Results | 53 defences, 44 chases, 3 ties. 73 first innings reached 120 legal balls, 37 matches reached 120 in both innings, 45 innings ended all out |
| Wickets | 869 catches from 917 eligible attempts, 48 drops, 104 bowled, 264 run-outs, one LBW, no stumpings in this batch. Close keeper play tested separately |
| Returns | 6,569 throws, 370 overthrow boundaries including 65 with crossing and three with a completed run |
| Final failures | Zero unresolved deliveries, timeouts, duplicate events, scorecard inconsistencies or illegal bowling rotations detected |

[All seeds](../Saved/FullMatch/Summary.csv) · [All events](../Saved/FullMatch/Events.csv). C++ checks include duplicate rejection and reconstruction of the scorecards. From the repository root run py Tools/VerifyFullMatch.py to independently accumulate the 200 innings, check the 100 results and compare all 202 rendered rows against seed 1. Verification also checks film metadata against the capture log. This does not prove arbitrary input sequences, cross-platform identity or every visual frame.


## Initial calibration

[Cricsheet](https://cricsheet.org/matches/) provides the [IPL JSON archive](https://cricsheet.org/downloads/ipl_json.zip) under [ODC Attribution 1.0](https://opendatacommons.org/licenses/by/1-0/). Local ZIP SHA-256 was 46FF2F5E41147510A55502E52EA8761B216A319974CAD907D6FF2D8C2D4BE495. Tools/FullResults.py selects scheduled 20-over games with two innings, a winner and a 20-over chase allocation, excluding method results, innings penalties and super overs. The comparison includes short chases. The IPL selection excludes ties. Both reference summaries were inspected and both physical groups rerun during development, so the split is exploratory. No data was loaded into player decisions.

| Metric | IPL 2023–24 | IPL 2025–26 | Seeds 1–50 | Seeds 51–100 |
| --- | ---: | ---: | ---: | ---: |
| Matches | 141 | 138 | 50 | 50 |
| Innings runs mean ± population SD | 179.13 ± 34.37 | 186.95 ± 36.14 | 111.12 ± 34.87 | 106.94 ± 34.56 |
| First innings mean | 186.50 | 194.38 | 117.64 | 111.96 |
| Runs/over in overs 1–6 | 9.08 | 9.95 | 8.52 | 8.09 |
| Overs 7–15 | 8.62 | 9.19 | 3.13 | 3.08 |
| Overs 16–20 | 10.83 | 10.86 | 9.35 | 9.15 |
| Dots per 100 deliveries | 32.00 | 30.89 | 63.99 | 64.03 |
| Bat boundaries per 100 deliveries | 19.25 | 21.12 | 17.40 | 16.59 |
| Wickets/innings | 6.22 | 6.01 | 6.21 | 6.17 |
| Extras/innings | 8.98 | 8.73 | 2.93 | 2.44 |
| Off-bat 1 / 2 / 3 counts | 12572 / 2082 / 73 | 12105 / 1801 / 58 | 1045 / 555 / 14 | 1138 / 553 / 10 |
| Off-bat 4 / 6 counts | 4256 / 2331 | 4399 / 2612 | 2011 / 68 | 1925 / 51 |
| Chases / defences / ties | 68 / 73 / 0 | 80 / 58 / 0 | 23 / 25 / 2 | 21 / 28 / 1 |

[Distribution data](../Saved/FullMatch/Comparison.json) includes all deliveries for dots and boundary frequency. Off-bat run values can include overthrows. Phase rates divide team runs by legal deliveries and multiply by six.

Mission 004 had 64 blocks, 48 drives and eight leaves, with 91 contacts in 112 attempts. Mission 005 had 124 blocks, 80 drives, 62 leaves, 110 covers, 111 on-drives and 148 lofts with 352 contacts in 573 attempts. The new [shot diagnostics](../Saved/FullMatch/Contacts.csv) use the same shot order for codes 1–6. There were 15,179 contacts in 20,366 attempts plus 1,714 leaves. Fast, medium and spin contact rates were 84.76%, 85.03% and 59.09%. Phase rates were 83.06%, 64.34% and 84.26%. Ability bands 40 through 80 returned 68.38%, 66.46%, 71.46%, 74.92% and 77.93%. Different exposures prevent a causal interpretation.

**Realism remains below target.** Half as many dots would bring the model closer to the reference. Singles, sixes and extras are scarce. Run-outs and overthrow boundaries need investigation. Review spin pickup, gap choice, safe running calls, keeper reach and return accuracy before tuning power. Preserve independent unseen seeds for future validation.

## Performance and visual evidence

Visible windowed UnrealEditor-Cmd -game, D3D12, native 1920 × 1080, screen percentage 100, quality 3 for view distance, shadows, AA, textures and post-processing, motion blur off. Intel i7-11800H, 16 GB RAM and RTX 3060 Laptop GPU. This editor-hosted standalone sample excludes PIE, packaging and frame export. At 3× playback after five seconds of warm-up, 19 deliveries posted during 70.002 seconds.

| [Timing sample](../Saved/FullMatch/Times.csv) | Measurement |
| --- | --- |
| 13,683 intervals | 195.47 FPS average, 105.43 FPS 1% low from mean of slowest 137 intervals |
| Mean / median / p95 / p99 / peak | 5.116 / 5.017 / 6.238 / 7.409 / 61.803 ms |
| Intervals above 16.67 / 33.33 / 50 / 100 ms | 4 / 2 / 1 / 0 |
| Game / render / RHI / GPU mean (p95) ms | 4.04 (6.09) / 4.97 (5.98) / 2.00 (2.61) / 4.29 (5.04) |
| Process RAM start → end | 3,034,697,728 → 3,031,695,360 bytes |
| Reported peak local video memory | 644.69 MB |
| Scene | 44 actors, 1,020 components, 26 rigs of which 13 visible |

Thread times overlap. The [engine CSV](../Saved/Profiling/CSV/Profile%2820261215_112138%29.csv) covers a shorter 3,600-frame window with the first 300 excluded from thread statistics. [Native capture](../Saved/Screenshots/WindowsEditor/FullProfile.png) · [Benchmark log](../Saved/Logs/FullNative.log). The single 61.8 ms hitch remains unattributed. There was no net RAM growth in this sample. A full-match soak is still needed. [Mission 005](Mission005.md) retains the 40-second offscreen baseline of 188.7 average FPS, 105.8 low, 5.18 ms median, 7.90 ms p99 and one 67.36 ms hitch. Different viewing modes preclude a direct speedup claim.

The [film](../Saved/FullMatch/FullMatch.mp4) contains selected seed 1 plays and the final card. Unreal rendered offscreen highlights of events 1, 2, 7, 8, 28 and 128, advancing the intervening deliveries in sequence. Blender encoded 990 frames at 24 fps, 1440 × 810 H.264, 41.25 seconds. The complete match is available through the level. Preserve local evidence under Saved before rerunning exports.

[Run-up](../Saved/FullMatch/Frames/Ball0036.png) · [Contact](../Saved/FullMatch/Frames/Ball0060.png) · [Four](../Saved/FullMatch/Frames/Ball0270.png) · [Bowling change](../Saved/FullMatch/Frames/Ball0334.png) · [Running and return](../Saved/FullMatch/Frames/Ball0573.png) · [Keeper](../Saved/FullMatch/Frames/Ball0591.png) · [Run-out](../Saved/FullMatch/Frames/Ball0723.png) · [Chase](../Saved/FullMatch/Frames/Ball0758.png) · [Final card](../Saved/FullMatch/Frames/Ball0989.png)

## Animation and Mission 007

PlayerMotion.h exposes IPlayerMotionSink and a borrowed, read-only FPlayerMotion frame with plan, sample, field, identity, orientation, position, speed, extension, release timing and celebration state. AActionRig consumes this input. FPlayerBinding reserves proportions, stance and socket names for an adapter. The transient USkeletalMeshComponent test loaded Unreal's local DefaultSkeletalMesh under /Engine/EditorMeshes/SkeletalMesh and found one bone, joint1. This validates asset binding only. No human mesh, retargeting, production animation or IK was tested.

Start with one permitted human skeleton. Synchronize stance, trigger, run-up, release, grip, grounded feet, turns and gather against recorded samples before adding more characters. Check for foot sliding, intersections, stretched arms on low-ball celebrations and cuts between deliveries visible with the proxies. Keep animation downstream of adjudication and rerun the seed suite and native profile. Prioritize the middle-over scoring gap alongside this work.

## File inventory

- Updated AGENTS.md, Docs/Architecture.md, Docs/GameDesign.md and Docs/Roadmap.md. Added Docs/Mission006.md.
- Updated Source/CricketSimulation/Public headers and corresponding Private implementations for CricketMatch, LiveBall, PhysicalDelivery and Scorebook.
- Updated Source/LegacyCricket/Private/DemoFixture.h, FirstBall.h, LiveGround.cpp, LiveGround.h and Venue.cpp. Added MatchCard.cpp, PlayerMotion.h and Tests/CompleteTests.cpp in that tree.
- Added Content/Maps/L_FullMatch.umap and Tools/CreateFullMatch.py, EncodeFullMatch.py, FullResults.py and VerifyFullMatch.py. The three existing demonstration maps and Config are unchanged.
- Evidence links point to local ignored files. No automatic commit, push or new dependency installation.

