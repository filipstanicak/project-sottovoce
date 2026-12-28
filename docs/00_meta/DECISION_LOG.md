---
id: DOC-DECISION-LOG
title: Decision Log and ADR Index
version: 0.1.0
status: draft
owner: Documentation Architect
last_updated: 2026-12-28
depends_on: [DOC-GLOSSARY]
---

# Decision Log and ADR Index

Two things live here:

1. **§1 — the append-only log.** One line per decision, in chronological order. Never edit
   or delete a line; supersede it with a new line.
2. **§2 — the ADR index.** Decisions substantial enough to constrain future work get a full
   Architecture Decision Record in [`adr/`](adr/), and are indexed here.

**When does a decision need an ADR rather than a log line?** If any of these are true:

- It constrains how future features must be built.
- It adds something outside the [scope fence](SCOPE_FENCE.md).
- It would be expensive to reverse (more than a day).
- A reasonable engineer would ask "why did they do it that way?" six months later.
- It rejects an obvious alternative for a non-obvious reason.

Otherwise a log line is sufficient.

---

## 1. Append-only decision log

| Date | Ref | Decision |
|---|---|---|
| 2026-08-03 | — | Documentation corpus authored before any gameplay code, per stakeholder brief. |
| 2026-08-03 | — | Glossary and TUNABLES written first; every other document references them rather than restating values. |
| 2026-08-03 | ASM-0001 | Fictional city named **Vessalia**. |
| 2026-08-03 | ASM-0002 | MVP map is **Rione Vetraio**, the Glassmakers' Quarter (`MAP-VETRAIO`). |
| 2026-08-03 | ASM-0003 | Four personas selected for silhouette orthogonality: Vetraio, Cantatrice, Lucerna, Pesatore. |
| 2026-08-03 | ASM-0004 | Five non-playable filler archetypes defined; no player may resemble one. |
| 2026-08-03 | ASM-0005 | The core instrument keeps the plain functional name "the Compass"; no in-fiction alias. |
| 2026-08-03 | ASM-0006 | Balance design centre is 6 players; 4-player config is derived by documented scaling rules. |
| 2026-08-03 | ASM-0007 | Jog and run suspicion rates set at 4/s and 14/s (brief priced only sprint). |
| 2026-08-03 | ASM-0008 | Suspicion decay applies only at stroll speed or slower — the cliff between civilian and non-civilian speeds. |
| 2026-08-03 | ASM-0009 | Tier hysteresis of 5 points added to prevent silhouette-tint flicker corrupting an information channel. |
| 2026-08-03 | ASM-0010 | Kill facing cone set to 60° total; killing a target facing away from you is intended, not incidental. |
| 2026-08-03 | ASM-0011 | Compass pulse curve is a power curve, exponent 2.2, satisfying the "last 15 m feels different" requirement. |
| 2026-08-03 | ASM-0012 | Compass renders a ±12° cone with deterministic wobble — imprecision is a designed property, not an artefact. |
| 2026-08-03 | ASM-0013 | Compass lock fill time 1.6 s, chosen to exceed one NPC stride cycle so incidental gaps cannot complete a lock. |
| 2026-08-03 | ASM-0014 | Respawn constraint ≥ 40 m from killer, with a farthest-available fallback so the spawn system cannot fail. |
| 2026-08-03 | ASM-0015 | Loadouts locked for the whole match including across respawns, so kit knowledge stays durable. |
| 2026-08-03 | ASM-0016 | `SCORE-POISONED` specified and implemented but dormant in MVP; reserved for post-MVP `ABIL-NIGHTSHADE`. |
| 2026-08-03 | ASM-0017 | `SCORE-VARIETY` counts bonus types earned for the first time in the current life; resets on death. |
| 2026-08-03 | ASM-0018 | Suspicion sources are additive with clamp; instant sources are impulses. |
| 2026-08-03 | ADR-0001 | Engine Godot 4.7.1 stable, Forward+; GDScript for gameplay; C# only on profiled evidence. |
| 2026-08-03 | ADR-0002 | Server-authoritative netcode: 30 Hz tick, client prediction for the local pawn only, snapshot interpolation for remotes. |
| 2026-08-03 | ADR-0003 | Crowd NPCs use hierarchical finite state machines, not behaviour trees. |
| 2026-08-03 | ADR-0004 | Scoring implemented as event sourcing: an immutable `ScoreEvent` log, folded to produce the scoreboard. |
| 2026-08-03 | ADR-0005 | No gameplay constant may be a literal in a script; all live in `TuningProfile` resources. |
| 2026-08-03 | ADR-0006 | Strict one-way UI data flow: systems → event bus → view models → widgets. |
| 2026-08-03 | ADR-0007 | Crowd NPC transforms are server-replicated, not client-simulated from a shared seed. |
| 2026-08-03 | ADR-0008 | Pawn state machine uses state objects, not an enum-and-`match` block. |
| 2026-08-03 | ADR-0009 | Trunk-based development on `main` with short-lived feature branches; no long-running integration branches. |
| 2026-08-03 | ADR-0010 | Lag compensation rewinds the world for kill and stun validation only, clamped to 200 ms. |
| 2026-08-03 | ASM-0020 | The 30 Hz server tick is the authority clock for *all* gameplay, not only movement replication. |
| 2026-08-03 | ASM-0023 | All user-facing strings go through a string table from the first commit, despite localisation being out of scope. |
| 2026-08-03 | ASM-0027 | Documentation commits are per-document; the ~75 story files are committed in per-milestone batches. |
| 2026-08-03 | ASM-0028 | No document is promoted past `draft` until an implementation milestone has exercised it. |
| 2026-08-03 | ASM-0029 | Greybox map authored in-engine as primitives, committed as a `.tscn`. |
| 2026-08-03 | — | IP enforcement automated: a `banned_terms` grep runs in CI as a hard failure, with exactly two exempted files. |
| 2026-08-03 | — | Asset licence register enforced bidirectionally in CI: a missing row and a stale row are both build failures. |
| 2026-08-03 | — | Minimap, kill-cam and cosmetics recorded as permanent design laws rather than schedule cuts. |
| 2026-08-04 | ADR-0011 | Engine version pinned to **Godot 4.7.1 stable** (was 4.5). Recorded as a superseding ADR rather than an edit, because ADR-0001's own rule forbids absorbing a version change silently. |
| 2026-08-03 | ASM-0030 | **VOID since 2026-09-22 (ADR-0021).** Contract portrait starts unknown and is filled permanently by completing a Compass lock — reconciles the brief's HUD element with the rule that a hunter is never told their contract's persona, and gives the lock a payoff worth its cost. |
| 2026-08-05 | — | CI guards enumerate files through `.ci/repo_files.sh`, which falls back to `find` outside a git work tree and **fails on an empty or anchorless list**. `ip-guard` and `asset-inventory` had reported "clean" over zero of 739 files in a `git archive HEAD` extraction — the environment the checkpoint procedure uses. Rejected: making the guards merely skip outside git, which preserves the vacuous green and hides it better. TDD-12 §1.5. |
| 2026-08-26 | ADR-0013 | **Mechanical fidelity to the reference title is the design direction.** Where a rule here diverges from the reference, the reference wins unless the owner rules otherwise. |
| 2026-08-26 | ADR-0013 | Never-do #12 narrowed: the hit-direction ban is lifted and the prey warning is directional. "Nameplate" now means a **name** — a relationship marker on your own contract or your own revealed pursuer is permitted. |
| 2026-08-26 | ADR-0013 | Never-do #13 excepted once: **a committed kill is not interruptible.** Stun keeps its range advantage, tier gate, freeze and lockout; it no longer rescues a victim at the moment of commitment. Reverses GDD-02 §3.2 rule 1. |
| 2026-08-26 | ADR-0013 | `TUN-COMPASS-WARN-GIVES-DIRECTION` false → **true**. Reverses the rejection recorded under GDD-01 Law 5, which is preserved rather than deleted. |
| 2026-08-26 | — | The scoring table is **owed a re-pricing** and is not in ADR-0013. Moving thesis enforcement out of mechanics without moving it into scoring leaves speed neither punished nor discouraged. |
| 2026-08-26 | — | The re-pricing is **done**: `SCORE-SILENT` 100 → 200, `SCORE-PATIENT` 150 → 100, `SCORE-FOCUS` 100 → 150, `SCORE-RECKLESS` −50 → **0**. Invariant 18 rewritten from an ordering to a floor. **It narrowed the Patient : Aggressor ratio rather than widening it** — 2.68 : 1 → 2.55 : 1 — because removing the penalty is worth more to the Aggressor than the stealth uplift is to the Patient. |
| 2026-08-26 | ADR-0014 | **The escape verb is added to the MVP.** A hunter who alerts their prey enters a chase; sight refreshes a timer, absence drains it, and an empty timer costs the hunter the contract. Structurally a respawn without a death. |
| 2026-08-26 | ADR-0014 | `SCOPE_FENCE.md` IN #5 amended to name escape; the document is at 0.2.0. **The cut that pays for it is NOT decided** — recommended: defer `ABIL-WHISPERBOLT` to post-MVP. Recorded as an outstanding payment in §1.1 of that file. |
| 2026-08-26 | — | The reference's **multi-escape bonuses are refused, permanently.** They need two and three simultaneous pursuers; a Hamiltonian cycle gives every player exactly one incoming edge. The single-pursuer guarantee underwrites GDD-03 §7.4's validity proof and is not for trading. |
| 2026-08-27 | — | **The fidelity audit is redone: 21 faithful, 7 diverging, 4 missing, 4 blocked by our own rules**, against 17/12/7/4 on 2026-08-26. The row decomposition differs (36 against 40), so the totals are not comparable; the seven verdict changes are. Full table outside the repo per ADR-0013. |
| 2026-08-28 | — | **The ability pipeline exists and casts nothing.** US-0066, seven of eight. Five validations, integer-tick cooldowns started at activation, an aim that is **clamped rather than refused**, and a **reliable tell broadcast** — the one message in this game whose recipient list exists to include people rather than to withhold, because design law 3's failure mode is somebody not being told. **Cooldowns reset in `AbilitySystem.on_death` and not in `PawnContext.reset_for_spawn`**, where US-0062 expected them: a pawn is replayed by prediction. Closes US-0062's last open criterion. The eighth criterion — the locally predicted tell — needs a client that can cast, which is US-0071's. **And the four debug overlays now toggle with F3**, world tint included. |
| 2026-08-28 | — | **The scoring table is live: thirteen bonuses, judged at initiation.** US-0065. **`SYS-SCORE` is not a `GameSystem` — the fourth such call, for a fourth reason**: every bonus is judged at the `combat` stage, so a system at the `score` stage would answer one tick late. The two windows ride `SYS-SUSPICION` and `SYS-DETECTION`, which already read speed and sight. **TDD-10 §2.1's `PawnContext.speed_history` is amended to `MatchContext`** — a pawn is replayed by prediction, so a client would push twenty duplicate samples per reconciliation. **`SCORE-FOCUS` rides `can_lock`**, diverging from §2's literal *unbroken LOS* to unbroken *watching*: zero extra raycasts, and it closes US-0056's last open criterion. |
| 2026-08-28 | — | **Scoring is a log and a pure fold, and TDD-10 §1.3's own signature was the thing that had to go.** US-0064. `fold(events, tuning)` contradicts §1.2 and the struct, which both freeze the points on the event — a fold that re-read the tuning could produce a different total from the one the score feed already showed, which is exactly the two-sources-of-truth defect §1.1 argues against. Amended to `fold(events)`. **`ScoreAward` is new**, because `gdlint` refused an eight-argument constructor and `.gdlintrc` says that limit is a design signal rather than a style preference; an award is a claim a system makes and an event is what the log made of it. **`server_root.gd` split at 400 lines** into `MatchAnnouncer`, the one place a peer id becomes a wire slot. |
| 2026-08-27 | — | **The Compass cone's motion is chased over `TUN-NET-INTERP-BUFFER`.** Reported from the controls as *"not as smooth as I would like... I wouldn't say it stutters"* — which is a **quantisation staircase**, not a dropped frame: the wire sends the bearing as a byte, 1.41° a step, at 30 Hz, drawn at 144, and the wobble moves it slower than one step per tick. The drawn bearing and the drawn arc width now chase the authoritative values over the same buffer every other remote thing is drawn behind. **Not prediction**: the chase is strictly *older* than the simulation, never ahead. The camera's own yaw is deliberately not smoothed. **`test_compass_invents_nothing.gd`'s ban on the string `lerp_angle` was replaced by an assertion that the drawn bearing never crosses the value it was given** — a name-ban cannot tell smoothing from extrapolation. |
| 2026-08-27 | — | **The Compass ring closes where the lock starts working: `TUN-COMPASS-CONE-FULL-RADIUS` = `TUN-COMPASS-LOCK-RANGE` 20 m.** Third value in one day — 4.0 m, 6.0, then 20 — and every one of them was moved by somebody playing it rather than by an argument. **The second miss is the instructive one: 6.0 m was derived from `TUN-SUSPICION-OPEN-RADIUS` and was still wrong**, because that is the radius at which the *crowd* stops hiding you, not the radius at which *you* can pick a face out of it. A derivation is not a justification. Invariant 33's equality re-pinned; `net_readout.gd` now prints the contract's bucket and the arc it produces, because pricing the second miss meant estimating a distance from apparent capsule height off a screenshot. |
| 2026-08-27 | — | **The Compass ring closes at the space you are standing in.** The widening arc shipped that morning derived its full-ring radius from the half-width alone and closed it at **4.0 m**; the owner judged it too tight at the controls — *"currently i have to stand right next to the pray"*. The law has **two anchors** now, the far half-width and `TUN-COMPASS-CONE-FULL-RADIUS`, with the exponent between them computed to pass through both, so no third number can contradict the first two — and the near anchor is **derived rather than chosen**: it equals `TUN-SUSPICION-OPEN-RADIUS` 6.0 m, already this game's answer to how big the space you occupy is. **Invariant 33 amended** to that equality plus its original kill clause. **No source gives the reference's radius in metres**; what the sources give is that a complete circle means the target is *within range* — close enough to engage, not touching — which is what rules 4.0 m out. **290 tunables, 33 invariants.** |
| 2026-08-27 | — | **The Compass cone pointed the wrong way, and the fixed-angle arc was a design defect.** Two missing conversions — `HudRoot` read the camera node's Godot heading (yaw 0 faces −Z) and the widget mapped a world angle onto a screen angle whose sign runs the other way — composed into a front-to-back flip that drew **correctly at both shoulders**. Found by the owner playing it; the half-turn was **measured** off a rig built the way `CameraRig` builds one, and the mirror was found by the test written from that measurement. Separately the arc now covers a constant **length of ground** rather than a constant angle, becoming a whole ring at 4.0 m — the reference's behaviour, and the fix for a 12° arc that spanned 1.06 m at kill reach and would have named the body the lock exists to charge for. **289 tunables, 33 invariants.** |
| 2026-08-27 | — | **The stealth ladder was a cliff and is now a staircase.** `SCORE-SILENT` paid 200 at Anonymous and `SCORE-RECKLESS` 0 at Exposed, and **a kill at Noticed paid neither** — being glimpsed and being caught in the open scored the same. `SCORE-HALFSEEN` +50 is the missing rung and **invariant 32** keeps the ladder strictly descending and strictly positive. **289 tunables, 32 invariants.** |
| 2026-08-27 | — | **The re-audit's second finding is RETRACTED.** It reported a name collision on `SCORE-SILENT` — ours priced 200 like the reference's Silent but supposedly a different rung. **It is the same rung**: ours fires at Anonymous-at-initiation, theirs on a briefly-conspicuous approach that is clean at the kill, and both pay 200. GDD-07 §5.1 already said so and `IP_GUARDRAILS` §2.4 prescribes the name. **No rename.** |
| 2026-08-27 | — | **Streak bonuses are storied as post-MVP (`US-0099`), not proposed.** The reference has eight across two slots and this project has none — the only wholly absent system the re-audit found. It is **new scope with nothing left to pay for it**, and the losing streak must grant *utility* rather than points or it becomes a reward for dying. |
| 2026-09-25 | ADR-0022 | **Proposed: suspicion is what your contract sees.** Asked for by the owner after a recorded reference match, overruling owner decision 11's *wait for the playtest*. The reference keeps one meter per (hunter, contract), moved only by high-profile acts in the contract's sight and never recovering within a contract; ours is one global number read by seven consumers. The recording shows a hunter crossing roofs and running out of sight and still being paid the top rung, which ours would have paid 50 or nothing. The three rungs' values (300 / 200 / 50) were measured from the recording's results screen and already match. **Proposed, not accepted: nothing is built on it.** Of six sourcing questions the owner answered two the same day: any pursuer can be stunned (the stun floor goes), and no ability use is high-profile. |
| 2026-09-25 | ADR-0023 | **Cinderfall catches everyone in it, and the caster may kill there.** Owner decision: *"wie es im Original ist"*. The reference's cloud makes everyone around the caster cough, unable to run or fight back, and *cloud, then kill inside it* is its main use; the recording shows three such kills. The kill-block, the line-of-sight block and the +40 cost all go, a caught pursuer counts as stunned, and NPCs are caught too so the cloud does not name the players in it. Built by US-0104. |
| 2026-09-25 | ADR-0024 | **The HUD shows what the reference shows.** Owner decision: *"so treu wie möglich"*. Never-do #12 narrowed a second time: the global kill feed, player names in the HUD and a permanent own placement are lifted; names or markers over bodies stay banned, and the kill-cam is open. Also swept: GDD-06 §2.3's hit-direction row, a month stale after ADR-0013 set the warning's bearing to true. Built by US-0105; names wait on US-0078. |
| 2026-09-22 | ADR-0021 | **The hunter knows the face from the start.** Reported from the controls: *"Wie mein Opfer aussieht muss ich von Anfang an wissen … Wie macht das Original es?"* The reference shows the target's picture from assignment; ours (ASM-0030) showed `UNKNOWN` until a 20 m / 1.6 s Compass lock, on the argument that the persona collapses the crowd from 60–90 to 8–13. **That collapse is the game and M3 was built for it** — the clone floor and clone parity keep the 8–13 indistinguishable — so the hidden persona was a second protection against the same threat, and it made the one read the game is about (whose gait?) unlearnable until the lock did it. ASM-0030 is void; GDD-03 §8.5 loses its persona row; the lock keeps its 1.5 s reveal, `SCORE-FOCUS` and the `portrait_revealed` latch, now meaning *a lock completed*. **No wire change here**: the persona travels with the contract once players have one, which is US-0078's lobby. Owner decision 4 is closed with it. |
| 2026-09-15 | ADR-0020 | **Walking alone costs nothing.** Reported from the controls after the first timed match: *"Ich bin bereits exposed wenn ich mal alleine laufe ohne Gruppe."* It was designed: `TUN-SUSPICION-GAIN-OPEN` 6.0/s whenever no NPC stood within 6 m, at any speed, and with no decay while any source pays a walker reached **Exposed in 11.7 s**. The reference charges nothing for being alone — its meter moves on high-profile actions in the other player's sight, and walking is low profile wherever it happens. **Neutralised to 0 rather than removed**, on ADR-0013's `TUN-SCORE-RECKLESS` pattern: the ID, the field, the radius and the condition stay, and `SuspicionSources.of()` lists the `OPEN` bit only while its rate is above zero, so the HUD word and the number cannot disagree. Two things this raised are owner decisions rather than changes: the reference's meter is per relationship and sight-gated where ours is one number per player (decision 11), and the Final Contract's `×2` has no counterpart in the reference (decision 12). |
| 2026-09-04 | ADR-0019 | **A stunned pursuer fails the contract and is dealt a new one.** Reported from the controls as a statement of the reference's rule: *"if a pursuer gets stunned or the prey escapes, his contract is failed and he gets a new prey."* **Half of it was already true** — an escape has removed and reinserted the hunter since US-0097 — and a stun did nothing to the contract at all: the pursuer was frozen 4 s, exiled from that one target for 12 s, and **walked back to the same person**. `ContractSystem.report_stun` is `report_escape`'s own body with `Reason.STUNNED` on it, deliberately rather than a second route: the line that would drift first is `cycle.remember` before the removal, which is the only thing stopping the pursuer being handed straight back the person who stunned them. |
| 2026-09-04 | ADR-0019 | **`TUN-STUN-LOCKOUT` 12 s stays and its published reasoning is amended.** GDD-03 §10.2 justified the exile as *"without it a stun costs the hunter 4 seconds and they walk back"* — which this decision supersedes with a stronger version of the same argument. The exile is kept because it is a per-`(hunter, target)` rule that still binds if the cycle deals those two together again, and **removing it to tidy up would be the weakening never-do #13 forbids**. The prey is paid once: `TUN-SCORE-STUN` 200, never also `SCORE-ESCAPE`. |
| 2026-09-03 | ADR-0018 | **A Lunge into your pursuer stuns them, and design law 5 was wrong in every clause.** Owner decision 9. The reference's equivalent resolves against whoever it connects with, so half the ability — the defensive half — was absent. `TUN-SCORE-STUN` **100 → 200**, the reference's own number, and invariant 19 from `==` to `>`: a floor rather than a ratio, because a stun must still lose to a well-made kill. **Logged 2026-09-04** — this row and the index entry below were both missing, which is the third time this index has run short of the ADRs that exist. |
| 2026-09-01 | ADR-0017 | **The pawn state machine gains a fifteenth state, `Staggered`.** Three tunables have described it since M0 with nowhere to live (`TUN-KILL-CONTEST-STAGGER`, `TUN-STUN-INVALID-STAGGER`, `TUN-LUNGE-WHIFF-STAGGER`) and what was built instead is an initiation lockout, which blocks presses and leaves the player free to sprint away — so *"unable to act"* and *"flailing is strictly worse than doing nothing"* were both false. **The argument that decided it is that a lockout has no tell**: `state_id` is on the wire and `CombatLockouts` is on nobody's, so a prey who read a Lunge and watched the hunter whiff saw them stand up and walk away normally. Unblocks US-0070. |
| 2026-09-01 | ADR-0017 | **It is interruptible, and that is never-do #13 rather than a preference.** A whiffed lunger would otherwise be in a locomotion state, which is stunnable — a stagger stun could not reach would be a weakening dressed as an addition. The asymmetry with `StunAnim` is a rule: **you are protected while doing something, not while paying for having done it.** And it **keeps the camera**, because taking it is `Stunned`'s signature and nothing else may borrow it. |
| 2026-09-01 | ADR-0017 | **`TUN-KILL-CONTEST-STAGGER` models a mechanic the reference title does not have** — the contested kill and its bonus are the *sequel's*. Reported rather than acted on: it is a merged `TUN-` ID and a merged rule, and nothing in ADR-0017 depends on it. **The owner's to rule on.** |
| 2026-09-08 | — | **`SYS-MATCH` (US-0079) moves M6 -> M5.** Owner decision, taken after the dependency on US-0078 was re-examined criterion by criterion rather than assumed: every one of US-0079's criteria needs tick arithmetic, `Net.player_count()`, the already-built `ScoreEvent` multiplier or the already-M5 results screen (US-0077). The one real coupling is the COUNTDOWN **trigger**, satisfied by a minimum-player rule that the lobby later replaces rather than enables. **US-0098 does NOT move**: the M4 gate named four blockers for the playtest and the lobby is still M6. |
| 2026-08-27 | ADR-0016 | **The M4 gate is split: a technical exit at M4, the human playtest at M6.** US-0063 was run and one of ten criteria was met; **six could not be run at M4 by construction** — a playtest needs a match (US-0079, M6), a lobby (US-0078, M6), a HUD (US-0072/0073, M5) and a score (US-0064/0074, M5), and M4's story list contains none of them. ROADMAP's M4 row said *"playable end-to-end"* and was never true of that list. The playtest is `US-0098`. |
| 2026-08-27 | ADR-0016 | **Running it now was rejected as worse than not running it.** Q7 — *"did you understand why you died"* — would score near zero against a build that does not tell a player they died, and a number that low gets quoted later. It would measure M5's absence, not the design. |
| 2026-08-27 | — | **`RISK-NOT-FUN-SOLO`'s first-measurable moves M4 → M6.** Probability and impact unchanged — no new evidence about fun — and **a risk found two milestones later than planned is worse at the same score.** Recorded rather than softened. |
| 2026-08-27 | — | **The M4 loop had never been run end to end.** `test_the_m4_loop_resolves.gd` is the first test to drive press → death → repair → respawn through the shipped `MatchDirector`. It found that **`PawnStateId.DEAD` is never observable from outside a tick** — correct per GDD-02 §3's `Dead --> Respawning: corpse spawned`, and a trap for any client keying a death screen on `Dead`. |
| 2026-08-27 | — | ~~**Open, priced, not decided**~~ **SETTLED 2026-09-08, see the row below: moving `SYS-MATCH` (US-0079) from M6 to M5** would let the first playtest run a milestone earlier, and is the only single-story lever that does. M5 already ships a **results screen** (US-0077), which nothing can open without a match end. US-0079's stated dependency on the lobby is worth re-examining rather than assumed. |
| 2026-08-27 | ADR-0015 | **A kill needs a clear line to its contract.** TDD-10 §3's flowchart had no line-of-sight node and US-0060 reported the gap rather than inventing a rule. Settled by a measurement US-0054 created: a market stall is 2.0 m deep and its two derived lean spots sit `NAV_AGENT_RADIUS` clear of each face, so **the twelve blend spots form six pairs at 2.80 m against a 2.85 m reach** — mutually killable through the stall they hide behind. Sight is a **target-selection filter**, so a stranger in the open still absorbs the press. |
| 2026-08-27 | ADR-0015 | **`SYS-STUN` gains no sight gate, deliberately.** That would be a weakening and never-do #13 forbids it; the asymmetry is the range advantage's (3.35 m against 2.85). Asserted by a test so reversing it is a deliberate act. **The part of the decision most likely to want reversing.** |
| 2026-08-27 | — | **The contradiction ADR-0015 settles was mis-cited for two milestones.** TDD-10 §3.2 and US-0056 both attributed it to *"TDD-04 §10's test table"*; §10 is an interfaces section with no test table. The phrase is an **unticked** criterion in ADR-0010 describing an **NPC-occluded** line — which TDD-07 forbids by masking `has_los` to `WORLD`. It was never evidence either way. |
| 2026-08-27 | — | **The concealment rule was written twice** — `KillSystem._is_concealed` and an inline copy in `StunSystem`, both encoding GDD-03 §4.1.4. Now `CombatTargets`. Two copies of a targeting rule that disagreed would read as a hiding spot that works against one verb and not the other. |
| 2026-08-27 | ADR-0014 | **The cut that pays for the escape verb is chosen: `ABIL-WHISPERBOLT` is deferred to post-MVP.** Chosen on engineering cost — it is the only MVP ability needing a replicated moving entity, hit validation at an impact 0.55 s after the press (which `RewindClamp` has no rule for), and downstream bandwidth already at 105 %. **And it is the cheapest cut to reverse.** `SCOPE_FENCE.md` IN #4 reads three abilities, OUT #18 carries the reasons, and the document is at 0.3.0. |
| 2026-08-27 | ADR-0014 | **Costs recorded rather than hidden:** loadout variety halves (18 builds → 9), and **nothing in the MVP can reach a player on a roof** — the roof stratum is priced by `TUN-SUSPICION-GAIN-ROOF` and by scoring zero, which is an economic answer where Whisperbolt was the mechanical one. Revisit if `TEL-TIME-BY-STRATUM` shows roof time rising. |
| 2026-08-27 | — | **The published two-camper anti-camp finding is retracted.** *"Two campers on spawn points reduce it to one"* was measured against a rule this game does not have — the 40 m killer rule asked of both campers, where only one player is ever the killer. Corrected: a killer and an accomplice leave **two**, one body denies at most one spawn, and with a body on every spawn point the rule 7 fallback still places the victim **61.5 m** from their killer. **No rule for coordinating campers is needed.** |
| 2026-09-06 | — | Owner resolves the US-0073 layout conflict in favour of UI_UX_SPEC: contract portrait top-left, tier bottom-left. The local readability pass follows that arrangement, keeps instruments in the specified centred 16:9 band, and starts debug overlays hidden (F3 restores them). Completing a lock shows a status placeholder until an authoritative persona source exists; it does not complete the portrait acceptance criterion. |
| 2026-09-08 | — | Split Snapshot values/API from SnapshotCodec; keep ordered encoding, decoding and quantised fingerprints together, preserving the static decode API and exact wire bytes. The extra navigation hop is preferable to separating the two wire definitions. Standalone refactor, not a US-0079 prerequisite: its phase/timer fields already exist. [Decision and verification](../40_backlog/SPLIT_THE_SNAPSHOT.md). |
| 2026-09-09 | US-0077 | Results use the delivered event log and pure ScoreFold queries; the live feed remains private. Missing placement stays unknown until the server supplies it (owner decision); no client tie-break, persona, passive or player name is invented. Skip remains a server-owned request, never a local dismissal. |
| 2026-09-13 | US-0079 | **Owner decision 10: the final warning is an announcement, not a sixth phase.** `MatchPhase.Phase` keeps five members, because their ordinals are the wire and a name for something that changes no rules would remap every client's phase. The story's first criterion is amended from *"All six phases"* to five phases and one announcement, and ticked; US-0079 is done, eight of eight. The warning stays `MatchClock.warning_at` + `MatchSystem.final_warning_announced`, as built on 2026-09-08. |
| 2026-09-09 | US-0077 | Supersedes the temporary unknown-placement choice above: use ScorePlacement from 22c80e7, including explicit joint winners. Send skip through RequestWire; close only on authoritative RESULTS time zero. Keep input suppressed until a real phase change, and omit the unreplicated vote tally. |
| 2026-09-24 | US-0101 | **The district wears its personas, by owner request from the controls.** Every persona body — player and clone — wears ART_BIBLE §3's identity hue on its clothing, and a client dresses **nobody** until it holds both the seed and the players' roster, because dressing either half alone names every player. The roster rides `NET-S2C-LOBBY-STATE` (the M0 row, without its unwritten `ready`), `PROTOCOL_VERSION` 4. `GreyboxBody` retired in favour of an undressed `PersonaBody`. |
| 2026-09-29 | US-0105 | **The camera rests tilted 13° down, and the Compass lies round the legs where the reference draws it, by owner decision for reference fidelity.** Checking the framing first, as ADR-0024 asked, measured a level view with the pawn's feet below the frame and its shoulders on the screen's centre; the reference looks slightly down, feet near the bottom and the horizon at about a third. `TUN-CAM-REST-PITCH` −13° is new (297 tunables); arm length and height are unchanged. The Compass is a flat ring at a fixed spot, centred at 80 % of the frame's height and 270 px wide, as the reference's is — not projected under the body. The chase ring lies on the same ground. **Asked again when the review of #243 found the ring at the thighs rather than the feet**, the owner kept the reference's spot: the reference's ring circles the legs too, about 40 % of the figure above the feet. Up/down and the in-sight glow are the next PR: they need the contract's elevation on the wire. |
| 2026-09-29 | US-0105 | **The Compass says up or down and glows in sight, as the reference's does.** Up and down are `TUN-COMPASS-VERTICAL-THRESHOLD` 2.0 m either way — between a stall and the first stratum, and ours rather than sourced; three values, never a height. In sight is the chase's own sight, so no raycast is added and the glow cannot disagree with the chase bar. Three bits in the byte the portrait latch had alone: no bigger snapshot, `PROTOCOL_VERSION` 6. |
| 2026-09-30 | US-0105 | **The reference's one-line notices: a new pursuer on you, and you have taken the lead.** One byte on `NET-S2C-NOTICE` (`PROTOCOL_VERSION` 7) to the one player each is about, naming nobody. A new pursuer is announced for every newly announced contract except the countdown's first deal; the lead is the new sole top scorer above zero among the players still here, and only when points were paid. `TUN-UI-NOTICE-DURATION` 3.0 s is ours. |
| 2026-09-30 | — | **`CLAUDE.md` is rewritten to what is true now, 204 KB → 43 KB, and budgeted in bytes.** Loaded into every agent request, it had reached about 51 000 tokens a turn under a 4 000-line cap no table row could trip. The owner asked for it to be made lean. Its long form moved verbatim to `docs/00_meta/history/M5_the_match_and_the_reference.md`; `test_claude_md_stays_findable.gd` holds 60 000 bytes and 1 000 lines, and its premise's line floor came down from 1 000 to 300. CHECKPOINT.md §3.1 limits an entry to six lines. The road to M6 is ROADMAP §8.3. Rejected: trimming the history in place, which loses the reasoning this project keeps being saved by. |
| 2026-10-01 | ADR-0022 | **Any pursuer can be stunned (open question A, slice 5, built ahead of slices 1–4).** `TUN-STUN-MIN-TIER` neutralised 30 → 0, ID kept; invariant 7 is now *stun floor ≤ warn floor* (was `== TUN-SUSPICION-TIER-NOTICED`). **Owner decision the same day: the `stun_ready` hint lights for any figure in reach and cone, player or civilian**, so it names nobody — rejected: lit for the pursuer only (points them out of the crowd), and kept at Noticed (a hint that disagrees with the rule). Reported from the controls: *only the smoke grenade could stun my pursuer.* |
| 2026-10-02 | ADR-0025 | **Accepted: the hunter picks the figure — owner decision 14, *exactly as the reference*.** The kill goes to the selected figure, civilians included; a civilian killed instead costs the contract; the lock confirms nothing; the kill ring names nobody; the dash meets civilians as the reference's does. A civilian kill also reveals the killer's position, sourced in review. No rule of ours fills a gap: nine details (A–I) are to be sourced before US-0106 builds them. Built after US-0103, by owner decision. |
| 2026-10-04 | US-0103 | **NPCs lean at the stall counters and stand in conversation circles; lanes are parked.** A lean spot holds one figure, player or NPC (`LeanSpots`) — a player is refused where a civilian leans, a civilian never takes a held spot or steps aside. A stroll ends in a circle joined within 20 m or started at the nearest anchor; a full circle is a blend pocket (invariant 38, four NPCs, the reference's own crowd rule). Rejected: circles at random anchors — measured, their members never stood there together. Walking apart on seeded lanes is measured and not shipped: it cut shared lanes little and cost walking time. No bench exists in `MAP-VETRAIO`, so sitting waits on the layout. |
| 2026-10-09 | US-0107 | **A walking group walks the player, until they walk out — owner decision for reference fidelity.** The owner, from playing the reference; a player guide says the persona is *taken over by the AI*. The client writes the commands toward the slot (`InputBits.FOLLOW`, `blend_slot` in the own block, `PROTOCOL_VERSION` 9); the server still only judges the tolerance. **Rejected: the server moving the pawn**, which would make every tick of the blend a reconciliation. **Rejected: steering without facing the travel**, because a player looking back would backpedal at 0.55× and fall out — and a figure walking sideways in a procession is the one a hunter picks. GDD-03 §4.1.2's *mobility for agency* is kept by touching the stick handing control back. |
| 2026-10-06 | US-0107 | **A faint white net under every group and bench, and the blender's own group greyed on their screen alone — the owner's reading of the reference, from playing it.** Reported from the controls after US-0103: nothing said where a player could blend or whether they were. The net is drawn from `MapData.static_props` and from `NET-S2C-CROWD-GROUPS` (`PROTOCOL_VERSION` 8), tags the server computes from civilians alone so no net marks a player; a standing knot counts standing civilians only, stricter than the pocket, because a net under passers-by promises a blend that leaves. **Rejected: a status line of text**, which the owner first offered and the reference does not have. **Rejected: greying everyone within the pocket radius**, which would name the passer-by as one of the group. The grey is half way to grey, judged by looking: 70 % washed the persona's hue out. **Amended in review of #252: the grey names members, never the radius** — the server tags each civilian as standing, in a walking group or holding which prop, because distance had greyed one of a granted pocket's four civilians and a passer-by at a counter. **And a standing net is drawn only where the pocket is guaranteed at every point of it**, after a net per knot put three of four nets where the server refused the pocket; candidates are every standing civilian and the centre of its four nearest, after a 1.75 m partition lost a loose full circle. |
| 2026-10-04 | US-0103 | **Five benches in `MAP-VETRAIO`, fifteen seats, and NPCs sit on them.** The district had none, so neither a player nor a civilian could sit. Benches are level data (`VetraioLayout.BENCHES`), 0.45 m so the navmesh is cut round them, three seats each derived like the lean spots and added after them to `static_props`, so a counter's index is unchanged. The seats share `LeanSpots` with the counters: one figure per seat, a walk reserves and an arrival holds. Seated reads as standing until clips exist, on both sides. Three seats because the reference's bench is sat *between* others. Placed clear of every circuit, stall, spawn and anchor; one in Piazza Secca on purpose, GDD-03 §4.1.3's own counterplay. |
| 2026-11-16 | ADR-0026 | **Accepted: the art pass is procedural, and it starts before the playtest — owner decision 18.** The owner asked for the game to look finished, *every single aspect polished*. GDD-05 §7.2's gate (no art before a human playtest) is crossed, not met; what makes that affordable is that the art is derived from the generated map, so a moved wall re-dresses itself. Everything is code in the repository — shaders and geometry built at load — with no downloaded or generated asset file, which keeps IP_GUARDRAILS §4 intact and makes this the record its rule 7 asks for. The district is read as an island in a lagoon. **Honest about the ceiling**: this reaches a coherent, finished-looking place, not the literal fidelity of the request. Built first: US-0108, the district. |
| 2026-11-16 | — | **The reviewing agent is gone; the implementing agent reviews and merges its own work.** Owner: *"Codex gibt es nicht mehr zum Checken, du sollst alles selber machen."* From 2026-09-13 a second agent reviewed every pull request and released each merge. Now one agent builds, runs all three suites on the head, plants faults one at a time, sweeps the repository, and squash-merges once the required checks are green. `main` stays protected and is never pushed to. |
| 2026-11-16 | US-0109 | **One procedural rig for every figure, and clone parity by construction rather than by comparison.** ANIMATION_SPEC priced animation at about 195 clips on two rigs and guarded the pair with four layers. Under ADR-0026 there is one skeleton and no clip: a pose is read from how the body moves, where it stands and what it is doing, and none of the three says whether a player is behind it. **A figure is seated by the place, not by its blend**, because a client is never told another player's blend — any other rule would seat the civilians and leave the player standing. The spec's stride cycles are kept as numbers (1.15 s at blend-walk). Honest about what it is: poses, not performances. |
| 2026-12-28 | ADR-0027 | **Accepted: figures may be modelled files under CC0 or CC BY 4.0, at three distances.** Amends ADR-0026, whose option B is now taken. The repository is public, so a licence that allows use but not redistribution is refused. One flat limit of 8 000 triangles becomes 100 000 / 22 000 / 7 000 by distance; the credits screen comes with the first CC BY file instead of at M6. Nothing in the game uses it yet: US-0110 does. |
| 2026-12-28 | — | **The rules review, owner decision 19: everything as proposed.** The reference wins where a rule of ours disagrees, now said at the top of CLAUDE.md. The ~60 % balance target is dropped, not replaced, until several humans have played (the model says ~89 %; both were guesses). The kill-cam stays out until the same playtest: the reason against it fell with ADR-0024. Wordless voices are allowed from filler townsfolk and places, never from a persona's figure — a voice only some of them have would tell clones apart. The reference machine is an RTX 2060. |
| 2026-12-28 | — | **The integration budget is 220 s and enforced (owner decision 2).** `.ci/run_gut.sh` reads GUT's own time and fails a CI run above it. Locally it only warns, because a laptop running three suites at once says nothing about the suite. Rejected: keeping 180 s, which CI passed by two seconds and nothing checked. |
| 2026-12-28 | ADR-0028 | **Accepted: the game moves to Unreal Engine 5.9 — owner decision 20.** *"Ich möchte komplett auf UE5 wechseln."* Rules are carried over one at a time into a C++ core that includes nothing of Unreal, and each is held to the answers the Godot build gives; the Godot build stays playable, gets repairs only, and leaves at the gate in UNREAL_MIGRATION §4. Rejected: staying, which the Technical Director advised, and starting over from the documents, which would lose every correction that lives only in the code. |
| 2026-12-28 | — | **A document may not name a test that does not exist.** 105 of 295 named tests were ghosts, among them the guards for never-do 8 and 9, which are now written (`test_randf_confined.gd`, `test_pawn_determinism_grep.gd`). `test_documented_tests_exist.gd` holds the rest: a name that is not on disk carries *(no such file)*. Records — stories, ADRs, this log, the archive — are not read. |
| 2026-12-28 | — | **Three habits are dropped.** The lists of acceptance criteria in 28 design and rule documents (310 boxes, almost none ever ticked; criteria live in the stories), reading GLOSSARY and TUNABLES end to end each session, and the seven-line handoff block between two agents, of which there is one. |

---

## 2. ADR index

| ID | Title | Status | Supersedes | Date |
|---|---|---|---|---|
| [ADR-0001](adr/ADR-0001-engine-and-language.md) | Engine and language selection | **Superseded** by ADR-0011 | — | 2026-08-03 |
| [ADR-0002](adr/ADR-0002-netcode-model.md) | Server-authoritative netcode model | Accepted | — | 2026-08-03 |
| [ADR-0003](adr/ADR-0003-crowd-ai-architecture.md) | Crowd AI: HFSM over behaviour trees | Accepted | — | 2026-08-03 |
| [ADR-0004](adr/ADR-0004-scoring-event-sourcing.md) | Scoring as event sourcing | Accepted | — | 2026-08-03 |
| [ADR-0005](adr/ADR-0005-resource-driven-tuning.md) | Resource-driven tuning; no hardcoded constants | Accepted | — | 2026-08-03 |
| [ADR-0006](adr/ADR-0006-ui-one-way-data-flow.md) | One-way UI data flow via an event bus | Accepted | — | 2026-08-03 |
| [ADR-0007](adr/ADR-0007-crowd-replication.md) | Crowd replication strategy | Accepted | — | 2026-08-03 |
| [ADR-0008](adr/ADR-0008-state-objects.md) | State objects over enum state machines | Accepted | — | 2026-08-03 |
| [ADR-0009](adr/ADR-0009-branching-strategy.md) | Trunk-based development | Accepted | — | 2026-08-03 |
| [ADR-0010](adr/ADR-0010-lag-compensation.md) | Lag compensation scope and clamping | Accepted | — | 2026-08-03 |
| [ADR-0011](adr/ADR-0011-engine-version-pin-4-7-1.md) | Engine version pin — Godot 4.7.1 stable | **Superseded** by ADR-0028 | ADR-0001 | 2026-08-04 |
| [ADR-0012](adr/ADR-0012-slow-is-always-available.md) | Slowing down is always available, from every locomotion state | Accepted | — | 2026-08-05 |
| [ADR-0013](adr/ADR-0013-mechanical-fidelity.md) | Mechanical fidelity to the reference title | Accepted | — | 2026-08-26 |
| [ADR-0014](adr/ADR-0014-the-escape-verb.md) | The escape verb — a hunt that can be survived | Accepted | — | 2026-08-26 |
| [ADR-0015](adr/ADR-0015-a-kill-needs-a-clear-line.md) | A kill needs a clear line to its contract | Accepted | — | 2026-08-27 |
| [ADR-0016](adr/ADR-0016-split-the-m4-gate.md) | Split the M4 gate — technical exit now, human playtest at M6 | Accepted | — | 2026-08-27 |
| [ADR-0017](adr/ADR-0017-the-stagger-state.md) | The fifteenth pawn state — a failed action leaves you Staggered | Accepted | — | 2026-09-01 |
| [ADR-0018](adr/ADR-0018-the-prey-has-more-than-one-tooth.md) | The prey has more than one tooth — a Lunge stuns a pursuer; design law 5 revamped | Accepted | — | 2026-09-03 |
| [ADR-0019](adr/ADR-0019-a-stun-costs-the-contract.md) | A stun costs the pursuer the contract | Accepted | — | 2026-09-04 |
| [ADR-0020](adr/ADR-0020-walking-alone-costs-nothing.md) | Walking alone costs nothing — `TUN-SUSPICION-GAIN-OPEN` neutralised | Accepted | — | 2026-09-15 |
| [ADR-0021](adr/ADR-0021-the-hunter-knows-the-face.md) | The hunter knows the face from the start — ASM-0030 voided | Accepted | — | 2026-09-22 |
| [ADR-0022](adr/ADR-0022-suspicion-is-what-your-contract-sees.md) | Suspicion is what your contract sees | **Proposed** | ADR-0020, on acceptance | 2026-09-25 |
| [ADR-0023](adr/ADR-0023-cinderfall-catches-everyone-in-it.md) | Cinderfall catches everyone in it, and the caster may kill there | Accepted | — | 2026-09-25 |
| [ADR-0024](adr/ADR-0024-the-hud-shows-what-the-reference-shows.md) | The HUD shows what the reference shows — never-do #12 narrowed again | Accepted | — | 2026-09-25 |
| [ADR-0025](adr/ADR-0025-the-hunter-picks-the-figure.md) | The hunter picks the figure — owner decision 14, exactly as the reference | Accepted | — | 2026-10-02 |
| [ADR-0026](adr/ADR-0026-the-art-pass-is-procedural-and-starts-now.md) | The art pass is procedural, and it starts before the playtest — owner decision 18 | Accepted, amended by ADR-0027 | — | 2026-11-16 |
| [ADR-0027](adr/ADR-0027-licensed-files-and-three-distances.md) | Figures may be modelled files, under a free licence, at three distances | Accepted | — | 2026-12-28 |
| [ADR-0028](adr/ADR-0028-the-game-moves-to-unreal.md) | The game moves to Unreal Engine 5.9, rule by rule, held to the Godot build — owner decision 20 | Accepted | ADR-0011 | 2026-12-28 |

**Three rows were missing from this table until 2026-08-26** — ADR-0012, ADR-0013 and ADR-0014
existed as files and as §1 log lines while this index stopped at ADR-0011. Nothing was wrong
with the decisions; what was wrong is that the index a reader consults to find them did not
list them, which is [trap 14](../../CLAUDE.md)'s shape in a table rather than in a claim.
**Adding an ADR means adding a row here**, and the file list under `adr/` is the check.

### 2.1 ADR statuses

| Status | Meaning |
|---|---|
| **Proposed** | Written, not yet agreed. Do not build on it. |
| **Accepted** | In force. Code must comply. |
| **Superseded** | Replaced by a named later ADR. Kept forever; never deleted. |
| **Deprecated** | No longer in force, with nothing replacing it. Rare. |

### 2.2 ADR template

New ADRs use this shape exactly. Copy it. `test/arch/test_adrs_follow_the_template.gd` reads the
frontmatter keys off the block below and holds every ADR to them, in order; the one extra key it
allows is `superseded_by`, on an ADR whose status is `superseded`. *ADR-0012 and ADR-0015 to
ADR-0024 left out `supersedes:` until 2026-09-29, when the review of #240 found it; none of them
supersedes an ADR, so each says `none`.*

```markdown
---
id: ADR-####
title: <short imperative title>
version: 1.0.0
status: proposed | accepted | superseded | deprecated
owner: <name>
last_updated: YYYY-MM-DD
depends_on: [<ids>]
supersedes: <ADR-#### or none>
---

# ADR-#### — <title>

## Context
What forces are at play? What is true about the project that makes this a decision
rather than an obvious choice? Include the constraint that makes the easy answer wrong.

## Options considered
| Option | Pros | Cons | Verdict |

## Decision
One paragraph, imperative. What we are doing.

## Consequences
### Positive
### Negative — stated honestly; an ADR with no downsides is an ADR that has not been thought about
### Neutral / follow-on work required

## Compliance
How a reviewer can tell, mechanically, whether code complies with this ADR.

## Revisit trigger
The specific, observable condition under which this decision should be reopened.
```

---

## 3. How to append to this file

- Add your line at the **bottom** of the §1 table. Do not reorder.
- Reference the `ASM-` or `ADR-` ID if one exists; use `—` if the decision is small enough
  to live only as a log line.
- If your decision reverses an earlier one, write a new line saying so and naming the ID it
  reverses. Do not edit the old line.
- Appending to this file is part of the
  [Definition of Done](../30_bible/DEFINITION_OF_DONE.md) for any story that made a decision.
