# Development roadmap

Advance by evidence. Each milestone requires the previous regression suite, an updated technical report and a review of asset rights and recurring cost. No deadline or hardware baseline is assumed.

| Stage | Deliverable | Exit evidence |
|---|---|---|
| 001 Genesis | Independent scorer, integration interfaces, editor build and automation | Original and modified builds pass. Inspect every scoring test result. |
| 002 Scorebook | Versioned playing conditions, roster IDs, bowler limits, batting queue, byes, leg byes, free hits where applicable, crossing, dead balls, individual cards and event log | Replay a full limited-overs fixture. Reconcile extras, partnerships and bowler figures. Exercise final-ball ties, short chases, all-out replies and rejected inputs. |
| 003 The Ground | Saved Unreal venue, player pool, spectator cameras, event progression and live score ribbon | Verify the startup map, 13 active players, view switching, pause, stepping and unchanged match outcomes. See [Mission 003](Mission003.md). |
| 004 First Ball | Timed delivery intent, release, real flight and pitch contact in the existing venue | Validate release and bounce with measured inputs. Compare trajectories at different presentation frame rates. Extend to bat contact and fielding after this gate. |
| 005 The Live Ball | Three-over physical fixtures, eleven fielders, paired running, throws, replay and L_LiveBall | [Evidence and reviews](Mission005.md). Keep all three modes available. |
| 006 The Complete Match | Autonomous physical T20, versioned boundary scoring, real cards and tactical inputs | [Mission 006 tests, comparisons and gaps](Mission006.md). Keep unresolved decisions explicit. |
| 007 Human movement | Shared skeletal kit, motion adapter, cameras and [evidence](Mission007.md) | Verify grip, stride, release and crease sync at several playback speeds. Repeat physical batches and profile with representative skeletal cost. |
| 008 Player DNA proposal | Refine grip, eyelids, planting, throws and joint deformation on one permitted reference action | Validate motion against multiple angles and unchanged match evidence before expanding character count. |
| Later Persistence and Auction Pavilion | Local saves, migration, career records, verified archive, auction and season loop | Restore mid-match, rebuild standings, recover interrupted writes, enforce budget and squad rules. Demonstrate an empty historical archive safely. |
| Later Social simulation | Contextual speeches, conversations, press, commentary and fans | Trace factual lines to events. Test repetition, accessibility, muted playback and bounded morale changes. |
| 009 Private competition | Four manager seats, host authority, reconnect and spectator synchronization | Four clients converge after delay, duplicate commands and disconnects. Verify permissions and consistent auction outcomes. |
| 010 Release evaluation | Expanded formats, venues, scalability, accessibility and packaging | Run long saves, packaged regression, rights review and hardware benchmarks. Publish measured limitations. |

## Risk controls

Mission 004 delivered the isolated [First Ball laboratory](Mission004.md). Preserve the statistical match as the integration baseline. Broadcast polish, signature clips, stadium detail and crowd work remain deferred until physical play is more complete.

Mission 002 delivered the scorebook and brought the unattended statistical runner forward from stage 003. The remaining stage 002 work includes dead-ball adjudication and wider playing conditions. Focus stage 003 on decision tracing, richer captaincy and player matchups, reproducible intervention scenarios and model validation. See [Mission 002](Mission002.md) for evidence and exclusions.

- Resolve ambiguous rules before attaching animation. Keep a minimal delivery fixture for every dispute.
- Start with one venue and a small set of original motions. Expand only after contact quality and frame pacing are measured.
- Keep player attributes independent of calendar ageing. Compare eras using documented profiles and preserve unknown historical fields.
- Prefer local tools and authored content. Defer features requiring paid infrastructure. Request approval before any dependency installation.
- Treat competitive realism as an evaluation goal. Use blind viewer reviews, legal decision rates and sourced outcome distributions before making comparative claims.

Keep the Mission 006 calibration backlog open. Investigate low middle-over scoring, singles and sixes, high run-outs and overthrow boundaries, advanced swing, seam and spin, unusual dismissals and frame-time hitches independently of visual animation.
