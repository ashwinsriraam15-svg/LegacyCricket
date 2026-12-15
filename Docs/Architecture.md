# Technical architecture

## Current runtime

LegacyCricket is the Unreal composition point. Its private dependency CricketSimulation is a separate runtime module with only Core as a public dependency for platform and module support. The scorer has no world, tick, actor, asset, network, clock or random source. Mission 002 adds an in-memory match runner. The statistical outcome provider owns its random state.

FMatch owns two FInnings values and a phase. Apply accepts a resolved FDelivery by value and returns success. Read innings by const reference or copy a match for a branch. Configure a positive 16-bit over count per side. Zero disables scoring. Use one writer per match. References into that match reflect subsequent changes.

| Input | Runs field | Score change | Legal ball |
|---|---|---|---|
| Legal | Bat credit | Runs | Yes |
| Wide | Additional wides | 1 + Runs to wides | No |
| NoBall | Bat credit | Runs to bat and 1 no-ball | No |

For legal balls and no-balls, ECredit::Bye or LegBye redirects Runs to that extras category. A no-ball penalty is still charged to the bowler. Boundary is explicit in FDecision, distinguishing four completed runs from a boundary.

The caller adjudicates the call and awarded runs, including boundary allowances and stopping completed runs at victory. A wide boundary uses Runs = 4. No-ball and wide are mutually exclusive. A winning automatic penalty suppresses subsequent play. The scorer rejects unknown enums, negative runs, incompatible dismissals, score overflow, a wicket after winning runs and deliveries after closure. It does not judge physical plausibility.

Batter slots start at 1 and 2. Replace the dismissed pre-delivery slot with the next number, or 0 at ten down. Swap ends for odd Runs, reverse that choice for an additional crossing on an incomplete run-out attempt, then swap again on the sixth legal ball. Terminal slots are bookkeeping. The card leaves an unused batter as did not bat when the innings ends on a wicket.

Bowled, caught and LBW require a legal dot. Stumped accepts a legal dot or a wide without additional runs. Either batter can be run out in the supported model. Ten wickets or the legal-ball limit starts the chase or closes it. A higher reply ends play immediately. Equal scores at closure produce a tie.

Scope references for the initial subset include [MCC Law 17](https://www.lords.org/getattachment/MCC/All-Laws/2nd-Edition-of-the-2017-code-2019.pdf?lang=en-US#page=27) and [MCC Laws 21 and 22](https://www.lords.org/getmedia/fb835f83-68ae-4e44-b874-c8fe616163cb/BI-LANGUAL-MCC-LAWS-2022-ENGLISH-AND-KANNADA-AT-A-GLANCE-FOR-MCC-ACUK.pdf#page=120). Pin a reviewed edition and competition conditions before claiming format compliance.

## Scorebook and statistical simulation

FFixture captures ordered squads, XI keys, roles, options, seed, pitch, innings length and quota. Team zero bats first. FScorebook validates and copies the setup. Its two cards map persistent player keys to figures. The batting order maps one-based scorer slots to those keys. Before an attempt, Promote moves a reserve from the unused portion of the XI to the next slot, preserving the relative order of everyone else. A wicket immediately activates the next batter if play continues.

CanBowl locks an over on its first attempt, including a wide. At a new over it excludes the previous bowler and checks that the remaining quota fits alternating over slots. Record checks the decision and free hit, normalizes a winning automatic penalty, then calls FMatch::Apply. Card updates use awarded score differences. The event stores identities before play, the accepted decision, run categories, dismissal, innings snapshot and phase. BallNumber is the next one-based legal position and repeats for extras. Sequence is unique across both innings.

RunMatch pulls one FDecision at a time through IOutcomeSource. FStatisticalAI uses a 32-bit integer stream, match phase, matchup, pitch and chase pressure. For repeat simulation supply the original fixture and construct a fresh provider with its Seed. For replay pass the same fixture and ordered events to Replay. It rebuilds in a temporary book and checks every event before replacing state. Prefixes are valid. This detects inconsistent projections but does not authenticate input or persist the log.

## Ground presentation

The saved map contains ACricketGround and a player start. AGroundMode selects AGroundHUD and no controllable pawn. The venue builds grouped static mesh instances at BeginPlay. The ground is authored at the world origin, X along the wicket axis, Z up, in centimetres. Wicket anchors live at the two bowling creases. The actor owns a pool of 22 ACricketFigure actors, the spectator camera and a match timer.

FSpectator wraps the scorebook and seeded provider. Prepare reserves a single decision to expose the next bowler. Advance commits exactly that decision and prepares the next lineup. Camera cuts, HUD drawing and pausing consume no randomness. Changes of ends rotate the field and camera by 180 degrees. At full time, the last participants remain visible. The event history provides recent tokens and the card supplies individual figures. No motion is inferred from the score.

## Physical laboratory

L_FirstBall places AFirstBallGround, a venue subclass that takes the laboratory branch before FSpectator initialization. The statistical AI is never called here. The lab reuses the venue, game mode and camera actor. ADeliveryBall owns UBallFlightComponent, which holds the rendering-independent FDeliveryLab. FPlan carries bowling intent, player action profiles and surface properties. Fixed 1/480 s steps advance grip, release, observed response, relative blade sweep, bounce, rolling and post contact state. The integration uses centimetres and seconds directly. Only drag converts quantities through SI.

FActionProfile binds permanent player ID, handedness, stride, trigger movement, lift and follow-through to the driver. AActionRig consumes sampled joints, hand and blade transforms. The procedural limbs are replaceable with skeletal retargeting and foot or hand IK. Future celebrations should consume resolved results separately. Grip and collision blade share one pose. Keep game state independent of mesh transforms, graphics settings and camera timing.

Each attempt owns an isolated scorebook. Only supported outcomes may call Record and the successful commit latch prevents duplicate postings. Future fielding should extend the play area, continue integrating the same ball, resolve runner and boundary events and post once. Replay seeks into bounded current-trial samples without invoking the integrator, RNG or Record. See [Mission 004](Mission004.md).

## Proposed composition

MatchServices.h defines abstract boundaries in the game module. FIntent carries delivery and shot plans and risk. IPlayTimeline reserves callbacks for trajectory, fielding, player actions, camera cues and reactions including celebrations. Payloads, dispatch, physics and animation remain future work. FTactics and FPlay are forward declarations.

| Boundary | Owner and contract |
|---|---|
| IManagement | Validate eligible lineup, captain defaults, tactical windows, fields, budgets and auction bids before accepting commands. |
| ICricketAI | Convert observations, player DNA and tactics into decisions. Keep batting, bowling, fielding and captain policies separately testable. |
| ICricketPhysics | Resolve intent with a fixed simulation step in SI units. Emit trajectories and timed contacts. Convert metres to Unreal centimetres at presentation. |
| CricketSimulation | Apply a single adjudicated delivery. Add a rules adapter between physics and scoring to handle appeals, boundaries and dead balls. |
| IGraphics | Interpolate published play for cameras, stadium, crowd and scoreboard. Never sample rendered pixels for scoring. |
| IAnimation | Align original clips, foot plants, bat and release markers to timed play. Visual corrections cannot move authoritative contacts. |
| IDialogue | Consume confirmed events and relationship state for offline commentary, speeches, interviews and crowd cues. |
| IMatchStore | Append accepted events in sequence. Reconstruct snapshots and derived career records from the same stream. |

## Planned transaction and replay

1. Freeze a versioned ruleset, roster snapshots, venue, seed and command cutoff. Key each attempt by match ID and sequence, including extras. Over and ball alone cannot identify a delivery.
2. Resolve decisions from public observations and independent seeded streams per subsystem. Store sampled inputs and collision outcomes. Do not assume floating point physics is identical across machines.
3. Adjudicate the play, apply it to a match copy and verify totals, batter eligibility and phase. Publish only the awarded outcome, including any penalty truncation. Record rejected commands separately.
4. Commit the event and updated snapshot in one transaction. On failure keep the prior state and retry idempotently. Only then notify presentation and clients. FScoredPlay borrows play data for synchronous calls. Copy owned values before queueing asynchronous work.
5. Replay ordered events through the scorer and compare canonical field hashes after each over. Keep rendering on the game thread and simulation isolated from UObject access on workers.

## Storage and private sessions

Evaluate a local SQLite adapter using available engine support before choosing dependencies. Proposed tables include Match, PlayerEdition, TeamSelection, Command, Delivery, Snapshot and DerivedStat. Use composite unique keys for match and sequence. Record schema, rules and model versions. Back up before migrations and test rollback on interrupted writes. Use separate verified-history storage with source, licence, reviewer and revision. Reject unsourced LPL imports.

A private host validates manager identity, team authority, sequence and cutoff. Clients send intents and receive ordered events. Recover gaps from the last acknowledged snapshot. Reject duplicates and stale commands. Test disconnect, timeout, host loss and four-manager contention before release.

## Performance and quality

Target 1920x1080 at 60 FPS with a 16.67 ms frame budget. Profile game thread, render thread and GPU separately in packaged builds. Record hardware, settings, median, p95, p99 and hitches during a full stadium over and replay. Scale crowd detail, shadows and camera effects first. Keep physics steps and scoring identical across presets. Use headless regression runs for rules and separate rendered tests for contact alignment and frame pacing.

## Physical match adapter

[Mission 005](Mission005.md) adds a separate ALiveGround → FLiveBall → FScorebook path. The headless solver prepares one bounded recording from registered players, roster order, current score and optional pending instructions. Decisions use observations available at that simulation step. FDeliveryLab owns release and impact. FLiveBall owns the subsequent ball, possession, runs, dismissals and reset. Units remain centimetres and seconds. Release and flight integrate at 480 Hz, field frames at 120 Hz and assignment updates at 15 Hz.

Only a resolved dead ball may enter FScorebook through Commit. A failed preparation invalidates publication. Review preserves the previous official score. The renderer reads the current recording and poses pooled segments. Only the forward playback clock may request publication. Replay seeks within the current recording, with the official scoreboard retained. Do not persist the procedural rig as a source of truth. Future skeletal animation must consume the same physical positions and contact times.

## Full matches and rules

AFullMatchGround shares the live presentation controller. FullFixture selects eleven players, records the toss and orders teams before FScorebook construction. FLiveConfig.Full selects advanced tactics and physical execution independently of the scorer version. ECode::Original preserves prior event version 1. ECode::October2026 emits version 2 with separate throw and striker boundary semantics. FFixture controls legal overs, quota and free hits. Retain the exact fixture for replay. A version identifies a supported subset, without promising every international playing condition.

FLiveBall records release entitlement, subsequent grounding and award before publishing. A misfield uses ordinary boundary rules. Never infer crossing from final batter positions. FScorebook rejects mismatched overthrow arithmetic and replays versioned events transactionally. Headless CSVs are audit exports, without a CSV save-game loader.

IPlayerMotionSink receives a frame-local FPlayerMotion with player ID, action plan, release and observation times, tracked feet, facing, reach extension, grip and ball state through the sample and field frame. Keep animation assets, rig proportions, sockets and IK in the presentation layer. Never retain references across Prepare. See [physical T20 evidence](Mission006.md).

## Skeletal presentation

[Mission 007](Mission007.md) adds AHumanGround and an optional -Humans path to AFullMatchGround. AAthlete implements the existing motion sink on pooled poseable skeletal meshes. The actor root follows the recording. Per-frame two-link solves place limbs around independently sampled targets. Bind rotations map imported axes into the pitch frame. The pose is converted back to parent space, then refreshed for skinning and socket measurements. The bat blade is a weighted part on Willow. The ball remains a separate simulation-driven actor.

FPlayerAppearanceProfile is visual only. The authoritative FPlan supplies handedness, reach data and action timing. A new physical influence must enter simulation through a validated, versioned fixture or action model. Appearance, render LOD and view controls must stay outside the scorer. See [asset rights and reference workflow](HumanAssets.md).
