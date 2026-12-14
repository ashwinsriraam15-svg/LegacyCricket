# Mission 002 | The Scorebook & Cricket Brain

15 December 2026 · Baseline 3744144 · Win64 Development Editor · Rules v1 · Statistical model v1

## Outcome

The unattended runner finished all 100 distinct seeded T20 fixtures. Each match passed a separate card audit, event reconstruction and a second simulation with the same seed. No audited discrepancy, illegal rotation, incomplete match or replay mismatch was detected. The checks demonstrate reproducibility and internal consistency. No external performance dataset was used to calibrate or validate realism.

[Sample match](../Saved/Scorebook/Sample.md) · [200 innings CSV](../Saved/Scorebook/Batch.csv) · [Unreal test JSON](../Saved/ScorebookFinal/index.json) · [Editor log](../Saved/Logs/ScorebookFinal.log)

These files are local under ignored Saved directories. The automation regenerates the sample and CSV. They contain fictional teams and players only. There are no historical LPL imports.

## Demonstration

Seed 1, match 2001, seam surface. Harbour Kites recovered from 32/3 to 151/5. Kit Alder scored 76 unbeaten from 54 balls. Ember Owls needed 152 and finished on 141/6. The Kites won by 10 runs. The generated sample lists both XIs, dismissals, not-outs, unused batters, bowling figures, extras, stands, falls and selected attempts. Attempt 104 was a six off a no-ball. Attempt 105 was the free hit at the same legal position.

## Batch evidence

Seeds 1 through 100, 50 starts per team, alternating batting order with seed parity. Pitch cycles through balanced, seam and turning. Each XI has six designated options, with four overs per bowler. The table counts each seed once, excluding repeated runs and replay. Percentiles use nearest ranks and medians average the middle pair.

| Metric | First innings | Chase |
|---|---:|---:|
| Innings | 100 | 100 |
| Mean runs | 150.92 | 141.51 |
| Minimum / maximum | 96 / 212 | 97 / 178 |
| P10 / median / P90 | 125 / 149.5 / 184 | 119 / 141 / 164 |
| Mean wickets | 5.17 | 5.24 |
| All out | 2 | 4 |
| Legal balls | 11,964 | 11,404 |
| Attempts | 12,309 | 11,715 |
| Wide runs / no-ball penalties | 281 / 77 | 248 / 72 |
| Byes / leg-byes | 72 / 161 | 46 / 148 |

50 defences, 48 chases and two ties. Harbour Kites won 53 and Ember Owls won 45. Chases stop on reaching the target, which affects the second-innings distribution. The 24,024 attempts included 23,368 legal deliveries and 1,041 dismissals. Across both innings the counts for zero through ten wickets lost were 1, 6, 14, 27, 30, 34, 34, 18, 24, 6 and 6 respectively. Two fixed teams and correlated seed, pitch and batting order are insufficient for causal or balance conclusions.

## Implementation

- FProfile stores a stable positive ID, name, two roles, handedness, style and all requested attributes on a 0–100 scale. The fictional fixture builds two 12-player squads. FFixture checks identity uniqueness across squads, membership, distinct XIs, captain, keeper, bowling eligibility and capacity. Profiles are held in memory with no age progression.
- FScorebook owns a frozen fixture, FMatch, two individual cards and ordered events. FMatch retains the original scoring entry point. The book adds free hits, player attribution, quota and rotation checks, boundary flags, promotions, target and live rates. Select an unused batter with FDecision::Promote before an attempt. The book rejects invalid actions before committing the delivery.
- Events contain match and innings numbers, unique sequence, attempted legal position, pre-ball identities, bowler, shot and delivery plans, risk, free-hit status, promotion, awarded run categories, wicket details, post-ball innings and phase. Rebuild using the same fixture and FScorebook::Replay. Each reconstructed event must match, including its rules version. Prefix replay is supported. State replacement happens only on success.
- FStatisticalAI implements IOutcomeSource. It weighs pace or spin matchups, timing, technique, form, confidence, concentration, running, power, accuracy, variations, surface, phase, wickets, remaining balls, aggression and required rate. Captaincy uses a quota-aware selection with stamina and skill. The integer generator is local to the provider. A future physical provider can replace it. Graphics callbacks are declarations only.
- To simulate, construct FScorebook from a valid FFixture, construct FStatisticalAI with the fixture seed and call RunMatch. Read Match(), Card(0), Card(1) and History(). Use a fresh provider for seeded regeneration. The runner fails on rejected attempts and caps a match at 4,096 attempts to protect against a source returning endless extras.

## Rules and limitations

The default is an uninterrupted 20-over match with six legal balls per over, a four-over quota, no consecutive overs and a free hit after a no-ball carried through illegal deliveries. See [ICC T20I playing conditions, clauses 13 and 21](https://images.icc-cricket.com/image/upload/prd/rz8dfczzfiwa0pwzmcs3.pdf#page=36). A tie ends the simulation. Configurable 1–20 over fixtures and 1–4 over quotas are for scenarios, without automatic reduced-innings quota adjustments.

Batting balls include no-balls and exclude wides under the selected [scoring convention](https://images.secure-club.com/clubs/261/docs/ScoringGuide.pdf#page=10). Wides show runs, including additional wides. No-balls show automatic penalties. Byes and leg-byes do not count against the bowler. A maiden requires six legal balls and zero bowler charges, consistent with the [scorer reference guide](https://www.nswcusa.com.au/_files/ugd/aac121_4b2be606372342dfa5aadbf7a3d33492.pdf#page=1). Overs display completed overs and balls. Rate calculations use legal balls for team and bowling rates, balls faced for batting. Undefined numeric rates use zero and individual report cells display a dash when no denominator exists.

The provider supplies adjudicated runs, boundary and crossing flags. Supported dismissals are bowled, caught, LBW, stumped and either batter run out. Free hits allow only run-outs within that subset. The system does not adjudicate physical contact, leg-bye eligibility, appeals, unusual penalties, dead balls, short runs, overthrows, runs beyond six on a single attempt, other dismissals, retirements, substitutes, interrupted overs, field restrictions, rain adjustments or Super Overs. First-listed team bats first. No toss or automatic wicketkeeper switch.

Some ratings, including fielding and catching, are stored for future use. Fielder selection is simplified. Tactics and outcome probabilities are heuristics. There is no durable player database, serialized replay, session UI, animation, commentary or 3D trajectory generation. Stable IDs are supplied by the caller and uniqueness is checked within the fixture. Cross-platform determinism, packaging and frame rate have not been tested.

## Build and test record

Incremental baseline passed. UE 5.9.0, MSVC 14.50.35741 and Windows SDK 10.0.26100.0 built LegacyCricketEditor Win64 Development. Used -WaitMutex -NoHotReloadFromIDE -NoUBTMakefiles -DisableUnity -NoPCH -NoSharedPCH -NoUBA. The final build succeeded in nine actions. Headless UnrealEditor-Cmd with NullRHI ran LegacyCricket.Scoring and exited 0. Both automation runs passed. Final JSON recorded eight successes with zero test errors or warnings. See [AGENTS.md](../AGENTS.md) for rerun commands.

| Test | Result | Coverage |
|---|---|---|
| Rejection, Results, Strike, Wickets | 4 passed | Unchanged Mission 001 regression suite |
| Selection | Passed | Invalid roles, duplicates, reserve, capacity, keeper, over lock, adjacent overs, quota, maiden accounting |
| Cards | Passed | Extras, free-hit carry, strike, boundaries, batting order, crossing, dismissals, rates, fall and stand totals |
| Endings | Passed | All out, target, winning boundary and penalty, tie, closure and corrupted replay rejection |
| Autonomous100 | Passed | Completion, independent reconciliation, legal rotations, replay, seeded repeat and local output |

Existing Fab warning about ToolsetRegistry remains. Startup also emitted TextureGraph and ModelContextProtocol warnings. No unrelated plugins were changed. Unreal expanded DefaultEngine.ini during testing. Its clean pre-test version was restored after checking the generated changes. No blocker remains for the verified target. No installs, paid services, commits or pushes.

## File inventory

| Change | Files |
|---|---|
| Updated | AGENTS.md, Docs/Architecture.md, Docs/GameDesign.md, Docs/Roadmap.md |
| Updated | Source/CricketSimulation/Public/CricketMatch.h, Source/CricketSimulation/Private/CricketMatch.cpp, Source/LegacyCricket/Private/MatchServices.h |
| Added | Source/CricketSimulation/Public/Scorebook.h, Source/CricketSimulation/Private/Scorebook.cpp, Source/CricketSimulation/Private/StatisticalAI.cpp |
| Added | Source/LegacyCricket/Private/Tests/ScorebookTests.cpp, Docs/Mission002.md |

## Recommended Mission 003

Add captain decision explanations, field-dependent choices and paired-seed tactical experiments. Preserve a versioned fixture and event stream on disk and verify restart from any over. Expand edge-case rules before tuning distributions against properly licensed, reviewed reference data.
