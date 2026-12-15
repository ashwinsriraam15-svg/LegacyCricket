# Development roadmap

Advance by evidence. Each milestone requires the previous regression suite, an updated technical report and a review of asset rights and recurring cost. No deadline or hardware baseline is assumed.

| Stage | Deliverable | Exit evidence |
|---|---|---|
| 001 Genesis | Independent scorer, integration interfaces, editor build and automation | Original and modified builds pass. Inspect every scoring test result. |
| 002 Scorebook | Versioned playing conditions, roster IDs, bowler limits, batting queue, byes, leg byes, free hits where applicable, crossing, dead balls, individual cards and event log | Replay a full limited-overs fixture. Reconcile extras, partnerships and bowler figures. Exercise final-ball ties, short chases, all-out replies and rejected inputs. |
| 003 The Ground | Saved Unreal venue, player pool, spectator cameras, event progression and live score ribbon | Verify the startup map, 13 active players, view switching, pause, stepping and unchanged match outcomes. See [Mission 003](Mission003.md). |
| 004 First Ball | Timed delivery intent, release, real flight and pitch contact in the existing venue | Validate release and bounce with measured inputs. Compare trajectories at different presentation frame rates. Extend to bat contact and fielding after this gate. |
| 005 Fielding and live ball | Extend First Ball past the pitch, add keeper and fielder interception, dead-ball and boundary adjudication. | Reconcile every posted outcome with the physical event log and keep unresolved plays explicit. Test catches, rope contact and misses before expanding to running. |
| 006 The Dugout | Manager commands, bowling changes, order, placements and tactics with AI fallback | Replay logged interventions at the same cutoffs. Reject invalid changes. Confirm autonomous play remains viable. |
| 007 Persistence and Auction Pavilion | Local saves, migration, career records, verified archive, auction and season loop | Restore mid-match, rebuild standings, recover interrupted writes, enforce budget and squad rules. Demonstrate an empty historical archive safely. |
| 008 Social simulation | Contextual speeches, conversations, press, commentary and fans | Trace factual lines to events. Test repetition, accessibility, muted playback and bounded morale changes. |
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
