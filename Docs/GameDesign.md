# Legacy Cricket | Game design

## Match promise

Watch two AI teams play an entire match, from selection to the last ball. A manager can leave both captains in charge or intervene between deliveries. The simulation remains credible with the camera disabled. There are no manual shot or bowling inputs. The initial scoring slice uses one innings per side, eleven batters, six valid balls per over and a configurable limit defaulting to twenty overs. Other formats need separate playing conditions.

## Manager journey

1. In the Auction Pavilion, scout skill ranges, playing roles and availability. Assemble an eligible squad under a competition budget. Use fictional in-game funds only. Publish the lot order, bid clock, tie policy and remaining requirements before bids. An AI bidder must obey the same constraints.
2. In The Dugout, compare matchups, pitch observations, workloads and confidence. Choose the XI, captain, batting queue and bowling plan. Save plans as preferences with explicit overrides. Unfilled legal choices pass to the captain.
3. Watch the broadcast or select a tactical view. The score ribbon shows runs, wickets, overs as completed overs and balls, striker, bowler and target. The scorecard explains extras and dismissals. Offer pause, replay, accelerated play and return to live. Speed never changes the results of identical commands.
4. Queue a bowler for the next eligible over, reorder unused batters, move fielders or adjust intent. Show the effective delivery and reject illegal or stale choices with reasons. A delivery already in progress runs to completion. Allow a wicket break before confirming the incoming batter in a future lineup model.
5. Review a timeline of decisions and outcomes, player conversations and press questions. Store scorecards and season totals with their originating save. Allow quiet mode with subtitles, reduced camera motion and independent crowd and commentary levels.

## On-field behavior

Player DNA combines handedness, release geometry, pace, spin, shot repertoire, footwork, reaction, stamina, risk preferences, temperament and signature movement. Separate stable ability from temporary fatigue, confidence and conditions. No mandatory ageing. Cross-era selection uses explicit edition snapshots. Unverified attributes remain labelled estimates or use fictional players.

The captain weighs wickets in hand, scoring pressure, field restrictions, batter weaknesses, bowling quota and fatigue. A defender might protect the straight boundary while inviting a risky single. Batters perceive line and length with uncertainty. Fielders select intercepts and relay throws from observed trajectories. Neither team sees future random draws. Evaluate choices using situation-specific distributions across seeds, never a required winner.

Model release, seam and swing, bounce and spin, bat contact, outfield drag, boundary crossings and running races. Use the same timed contact and trajectory data for umpiring and animation. Show original stadiums, lighting, pitch wear, crowd sections, broadcast cuts and signature actions. Prioritize readable ball flight and foot placement over spectacle.

## Social and historical layers

Use local authored dialogue with AI context selection. Team speeches draw on roles and recent play. Conversations remember promises. Press questions, commentary and fan reactions cite actual events and avoid invented statistics. Cooldowns suppress repetition. Any morale effects must be bounded and inspectable. Speech cannot change an awarded score.

Private play targets up to four managers in a closed competition. Assign team authority before play, with spectators for uninvolved teams. Use an agreed decision window and captain fallback on timeout. Rejoining managers recover a snapshot and subsequent events.

Keep verified LPL history separate from simulated competitions. Show an unavailable state when evidence is absent. Never infer missing results from later standings. A fictional match must remain visibly simulated even when it involves cross-era players.

## First playable acceptance

Mission 004 introduces a separate L_FirstBall delivery lab. Watch a procedural run-up, release and batter response, compare surface presets or review the sampled path in slow motion. No spectator input selects a shot or steers a delivery. The full T20 in L_CricketGround remains statistical. Only promote physical play into matches after fielding, running, umpiring and boundary decisions can complete the scoring contract.

Mission 003 presents the fictional Harbour Kites and Ember Owls in a runtime stadium. The spectator controls time and seven views. The ribbon labels statistical simulation. Player positions change at event boundaries. Bowling actions, ball flight, live tactical intervention and replay cinematics remain future work.

Two AI teams must finish unaided, explain every score change, replay identically from recorded inputs and accept a legal between-ball tactical change. A second run with unchanged commands and a different camera must yield the same scorecard. The camera comparison remains a future acceptance test.

## Live Ball prototype

L_LiveBall follows two fictional XIs for up to three overs each. The spectator watches a physical run-up, shot decision and field response. Provisional running progress stays separate from the official total. A review stops the fixture and identifies the missing rule. Replay covers the current delivery to the viewing point. Manager keys queue a bowling preference, promotion or field preset for the next applicable setup. Unattended play uses the captain's legal selection. See [Mission 005](Mission005.md) for controls and known limitations. L_CricketGround remains the statistical T20 and L_FirstBall the isolated delivery lab.

## Complete match prototype

L_FullMatch defaults to a seeded, unattended twenty-over league match between fictional XIs. Watch the toss outcome and current field intent, queue legal changes, accelerate or use Tab to inspect both cards. A tied regulation match stands as a tie in this league. The score comes from the physical recording. Cricsheet aggregates are offline comparison material only. Signature motion, new player assets and long-term manager careers remain separate milestones.

## Human player prototype

L_HumanPlayer presents fictional athletes in two team kits, including close-up spectator views and slow replay. All match actions remain autonomous. Equipment and animation follow the recorded shot or miss. Cosmetic variants imply no change in skill, era, age or career. The original proxy levels remain available for comparison. See [Mission 007](Mission007.md).
