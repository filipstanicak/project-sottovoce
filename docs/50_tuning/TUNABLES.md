---
id: TUN-INDEX
title: Tunables — Single Source of Truth
version: 0.1.0
status: draft
owner: Documentation Architect
last_updated: 2026-12-28
depends_on: [DOC-GLOSSARY]
---

# Tunables — Single Source of Truth

**Every number in Project Sottovoce is defined here, exactly once.** No other document
states a gameplay value; other documents cite the `TUN-` ID. No script contains a gameplay
literal; every value is read from a `TuningProfile` resource whose fields are generated
from this table.

This is the most-referenced document in the corpus. Treat a change to it as a change to the
game.

---

## 1. How to use this document

### 1.1 Row format

Every row has five columns, and none may be empty:

| Column | Meaning |
|---|---|
| **ID** | `TUN-<DOMAIN>-<NAME>`, uppercase, hyphenated. Immutable once merged. |
| **Value** | The shipping default. |
| **Unit** | `s`, `m`, `m/s`, `deg`, `pts`, `/s`, `Hz`, `ms`, `×`, `count`, `%`, `bool`. |
| **Range** | The legal tuning range. Outside it, the value is a bug, and CI asserts this. |
| **Rationale** | One line. *Why this number and not a different one.* Never "feels right". |

### 1.2 The mapping to code

Each domain section maps to one `TuningProfile` sub-resource:

```
data/tuning/default/
├── movement.tres      → MovementTuning     (§2)
├── suspicion.tres     → SuspicionTuning    (§3)
├── compass.tres       → CompassTuning      (§4)
├── combat.tres        → CombatTuning       (§5, §6)
├── contract.tres      → ContractTuning     (§7)
├── abilities/*.tres   → AbilityData        (§8)
├── crowd.tres         → CrowdTuning        (§9)
├── match.tres         → MatchTuning        (§10)
├── scoring.tres       → ScoringTuning      (§11)
├── camera.tres        → CameraTuning       (§12)
└── net.tres           → NetTuning          (§13)
```

Field names are the ID with the domain prefix stripped, lowercased, underscored:
`TUN-SUSPICION-DECAY-BASE` → `SuspicionTuning.decay_base`.

The mechanical rules are in [`../30_bible/DATA_SCHEMA.md`](../30_bible/DATA_SCHEMA.md).

### 1.3 The change procedure

1. Change the value **here**, in the same commit as the `.tres` change. Never one without the other.
2. If the new value is outside the stated Range, change the Range too and say why in the Rationale.
3. Append a line to [`../00_meta/DECISION_LOG.md`](../00_meta/DECISION_LOG.md).
4. If the change affects the balance model, update
   [`BALANCE_MODEL.md`](BALANCE_MODEL.md) and re-run its worked examples.
5. Re-run `gut -gtest=test_tuning_ranges.gd`, which asserts every field is inside its Range.

### 1.4 Authority

Values are **server-authoritative**. A client's `TuningProfile` is overwritten by the
server's at match start (`NET-S2C-TUNING-SYNC`). A client with mismatched tunables is
corrected, not kicked — a mismatch is far more likely to be a stale build than an attack,
and kicking makes that diagnosis harder.

---

## 2. Movement and traversal — `SYS-PAWN`, `SYS-TRAVERSAL`

### 2.1 Speed states

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-SPEED-BLENDWALK` | 1.4 | m/s | 1.2–1.6 | Must equal `TUN-CROWD-NPC-SPEED-STROLL` exactly. If a player at blend-walk moves at a different speed from the NPCs around them, they are readable from motion alone and anonymity is dead. |
| `TUN-SPEED-STROLL` | 2.2 | m/s | 1.8–2.6 | The "purposeful civilian" speed. Fast enough that crossing the map is not tedious (120 m ≈ 55 s), slow enough to remain suspicion-free. This is the speed a good player travels at. |
| `TUN-SPEED-RUN` | 4.5 | m/s | 4.0–5.0 | The commitment speed, and the first that costs anonymity — the ladder has no rung between it and Stroll. Twice `TUN-SPEED-STROLL` for 14/s where stroll pays nothing, a ratio deliberately unfavourable so that running is a decision, not a default. The old Jog rung sat at 3.4 and is deprecated; a player who needs to reposition cheaply now does it at stroll, which is free. |
| `TUN-SPEED-SPRINT` | 6.2 | m/s | 5.6–6.8 | 4.4× blend-walk. Fast enough to catch a fleeing target across a plaza, expensive enough (`TUN-SUSPICION-GAIN-SPRINT`) that you reach **Exposed** in 2.8 s. Sprinting is a countdown, not a state. |
| `TUN-SPEED-CLIMB` | 2.8 | m/s | 2.4–3.2 | Faster than stroll, so the roofs really are a highway. Combined with `TUN-SUSPICION-GAIN-CLIMB` this is the "roofs are fast but cost anonymity" trade the level design exists to exploit. |
| `TUN-SPEED-ACCEL` | 18.0 | m/s² | 12–26 | Reaches sprint in 0.34 s. High, because input latency must not feel like sluggishness; the *cost* of sprinting is suspicion, not acceleration. |
| `TUN-SPEED-DECEL` | 24.0 | m/s² | 16–34 | Stopping is faster than starting, so that "stop and blend" is instantly available. This asymmetry is the thesis in the acceleration curve. |
| `TUN-SPEED-TURN-RATE-GROUND` | 540 | deg/s | 360–720 | Turning is not throttled by speed state — a player must always be able to look. |
| `TUN-SPEED-RUN-RESOLVE` | 0.15 | s | 0.08–0.35 | **The window in which `INPUT-RUN` means neither Run nor Sprint yet.** A second press inside it is a double-tap and opens Sprint; still held when it expires means Run. **One window, not two.** With a separate double-tap window the pawn reaches Run first and escalates out of it a moment later, which is the "it runs a little bit before it sprints" this replaced — so this single number is both the delay before Run and the gap a double-tap must beat. Shorter is a snappier Run and a tighter double-tap, and that trade is the whole tunable. Replaces `TUN-SPEED-RUN-HOLD`, `TUN-SPEED-SPRINT-HOLD` and `TUN-SPEED-SPRINT-DOUBLETAP`. |
| `TUN-SPEED-STICK-DEADZONE` | 0.15 | × | 0.05–0.25 | Below this, the left stick reads as no input at all. Not cosmetic: `wants_movement()` decides `→ Idle`, so a drifting stick would hold a pawn out of the one state where suspicion decays fastest. |
| `TUN-SPEED-STICK-BLENDWALK-MAX` | 0.3 | × | 0.2–0.45 | Left-stick magnitude at or below which a gamepad walks at blend-walk without holding the modifier (§1.3). Promoted from prose; it is the pad's half of the most important key in the game. |
| `TUN-SPEED-TRIGGER-RUN` | 0.75 | × | 0.5–0.95 | Analogue trigger pull at or above which `INPUT-RUN` reads as held at all. It used to split partial (jog) from full (run); with the Jog rung deprecated there is nothing for a partial pull to mean, so below this the trigger simply does not run. A pad player who wants a cheap speed uses the stick's blend-walk band, which is the analogue advantage §1.3 actually defends. |
| `TUN-SPEED-BACKPEDAL-MULT` | 0.55 | × | 0.4–0.8 | Backing away from a hunter is possible but slow; the correct defensive answer is to blend, not to retreat. |

### 2.2 Traversal

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-TRAVERSE-VAULT-MAX-HEIGHT` | 1.1 | m | 0.9–1.3 | Waist height. Anything a civilian could plausibly hop. Above this it reads as athletic and becomes a climb. |
| `TUN-TRAVERSE-VAULT-DURATION` | 0.55 | s | 0.4–0.7 | Under the `TUN-FEEL-MAX-COMMIT` ceiling, so a vault never feels like a trap. |
| `TUN-TRAVERSE-MANTLE-MAX-HEIGHT` | 2.3 | m | 2.0–2.6 | Reachable ledge. Above this a climb is required. |
| `TUN-TRAVERSE-MANTLE-DURATION` | 0.95 | s | 0.8–1.2 | Long enough to be a visible commitment from 30 m — a mantle is an information event. |
| `TUN-TRAVERSE-CLIMB-MAX-HEIGHT` | 9.0 | m | 6–12 | One stratum transition (street → balcony, balcony → roof) in a single unbroken climb. |
| `TUN-TRAVERSE-DROP-SAFE-HEIGHT` | 4.0 | m | 3–5 | Below this, drop and keep moving. Above this, the drop-swing manoeuvre is required or the landing staggers. |
| `TUN-TRAVERSE-HOP-STANDING` | 2.6 | m/s | 1.8–3.4 | Upward impulse when `INPUT-TRAVERSE` resolves to nothing and the pawn is idle, blend-walking or strolling. `v²/2g` puts the crown at **0.34 m** — a hop, not a jump. It exists because Space in open ground used to do nothing at all (§7.2 case 7), which reads as a broken key rather than as the silence it was designed to be. **A hop costs no suspicion of its own** — it inherits whatever the current speed state charges. Design law 1 prices *speed*, and a hop is not speed; whether jumping on the spot in a market should cost anonymity anyway is deferred to M3, when there is a crowd to observe rather than an argument to have (US-0093). |
| `TUN-TRAVERSE-HOP-COMMITTED` | 4.2 | m/s | 3.2–5.4 | The same impulse from Run or Sprint: **0.90 m**, a real jump. **Two discrete values, not a curve** — the ladder is four rungs and a smooth speed→height function would reintroduce exactly the slider the rungs exist to replace. **No horizontal component is added at either rung**, so the arc's length is only the speed the player already had. |
| `TUN-TRAVERSE-DROP-MIN-HEIGHT` | 1.1 | m | 0.6–1.6 | **Below this an edge is a step, not a manoeuvre.** `INPUT-TRAVERSE` at the lip of anything shorter resolves to nothing and the player simply walks off under gravity, keeping the speed they had. Equal to `TUN-TRAVERSE-VAULT-MAX-HEIGHT` today and for the same reason — what a civilian could plausibly hop *up*, they can step *down* — but a separate ID because the two are separate judgements. It exists because the market stalls are 0.9 m: standing on one and pressing traverse gap-jumped a metre and threw the pawn's momentum away, on a lip you could have walked off. |
| `TUN-TRAVERSE-DROP-STAGGER` | 0.8 | s | 0.5–1.2 | The punishment for panicking off a roof. Not a death sentence; a window during which you can be killed. |
| `TUN-TRAVERSE-GAP-MAX` | 3.2 | m | 2.5–4.0 | The furthest jumpable gap. The metrics bible builds all rooftop gaps at 2.0 m (easy), 2.8 m (committed) or 3.6 m (impossible) so a player never has to guess. |
| `TUN-TRAVERSE-MAGNET-WINDOW` | 0.25 | s | 0.15–0.40 | Ledge-grab forgiveness. The player may press traverse up to 0.25 s late and still catch. Forgiveness is mandatory: parkour here is assisted, not simulated, and a missed grab must be a *decision* error, not an *timing* error. |
| `TUN-TRAVERSE-MAGNET-RADIUS` | 0.6 | m | 0.4–0.9 | Lateral snap distance to a ledge. Same reasoning. |
| `TUN-TRAVERSE-HOLD-FIRST` | 2.9 | m | 2.5–3.2 | The highest hold a standing or walking player takes from the ground: arm's reach and a short jump (ADR-0029). The top bar of a ground-floor grille and most door heads are inside it, the first string course is not. |
| `TUN-TRAVERSE-HOLD-FIRST-RUNNING` | 3.7 | m | 3.2–4.2 | The same at a run or a sprint: one step up the wall. The first string course, 3.6 m up, is inside it, so **a wall without a low hold is open only to somebody who has already spent the anonymity of running** (law 1). |
| `TUN-TRAVERSE-HOLD-REACH-UP` | 1.6 | m | 1.2–1.9 | From one hold up or down to the next. A long pull and a lunge. Measured on the district's fronts: at 1.3 m most of them end under the first floor's windows. |
| `TUN-TRAVERSE-HOLD-REACH-ASIDE` | 1.2 | m | 0.8–1.5 | From one hold sideways to the next, hand over hand. Two windows stand further apart than this, so between them something has to run along the wall. |
| `TUN-TRAVERSE-HOLD-ASIDE-SPEED` | 1.6 | m/s | 1.0–2.4 | How fast a body goes along a wall hand over hand (ADR-0031). It was the climbing speed, 2.8 m/s, which is six hand changes a second: nobody's arms do that, and in the reference going along a ledge is plainly slower than going up. |
| `TUN-TRAVERSE-LEAP-UP` | 2.4 | m | 1.8–2.8 | How far up a leap from one hold carries to another: pressed for, with the stick up (ADR-0030). A flight and not a pull, so it is over in the 0.7 s gravity takes for it. It must be longer than `TUN-TRAVERSE-HOLD-REACH-UP`, or pressing buys nothing. |
| `TUN-TRAVERSE-LEAP-ASIDE` | 2.8 | m | 2.0–3.4 | The same to either side: from one window to the next. Measured on the district, the bare wall between two of them is mostly 1.0 to 2.5 m wide. It must be longer than `TUN-TRAVERSE-HOLD-REACH-ASIDE`. |
| `TUN-TRAVERSE-PROBE-COUNT` | 3 | count | 3–3 | Chest, waist, foot. Fixed at three; the resolution priority list in [`../10_gdd/02_player_controller.md`](../10_gdd/02_player_controller.md) §7 assumes exactly these. |
| `TUN-TRAVERSE-PROBE-HEIGHT-CHEST` | 1.35 | m | — | Probe origin heights, measured from pawn origin. |
| `TUN-TRAVERSE-PROBE-HEIGHT-WAIST` | 0.85 | m | — | " |
| `TUN-TRAVERSE-PROBE-HEIGHT-FOOT` | 0.25 | m | — | " |
| `TUN-TRAVERSE-PROBE-LENGTH` | 0.9 | m | 0.7–1.2 | Forward reach of each probe. Longer than the pawn's radius so intent is detected before collision. |
| `TUN-TRAVERSE-INPUT-BUFFER` | 0.20 | s | 0.1–0.3 | A traverse input pressed this long before it becomes valid is queued, not dropped. |
| `TUN-TRAVERSE-GAPJUMP-LAUNCH` | 3.9 | m/s | 3.0–5.0 | Upward launch speed of a gap jump. Gives a ~0.8 s flight under the pinned 9.8 gravity, which is the figure §6's traversal cost table already quotes. Horizontal speed is derived from the gap the probes measured, not tuned: a gap at or under `TUN-TRAVERSE-GAP-MAX` is jumpable *always*, and a launch that sometimes fell short would make that a lie. |
| `TUN-TRAVERSE-GAP-ALIGN-ARC` | 20.0 | deg | 10–30 | Half-arc within which a gap jump auto-aligns to the crossing. Promoted from a bare "±20°" in [`../10_gdd/02_player_controller.md`](../10_gdd/02_player_controller.md) §7.3's forgiveness table, which was the one row there with no ID. Wide enough that eyeballing the far side is enough, narrow enough that it never turns you toward a gap you were not crossing. |
| `TUN-TRAVERSE-GAP-PROBE-AHEAD` | 0.6 | m | 0.4–0.9 | How far ahead of the pawn the downward gap probe starts. Promoted from prose in [`../10_gdd/02_player_controller.md`](../10_gdd/02_player_controller.md) §7.1. Far enough to clear the pawn's own 0.35 m radius, close enough that the edge is detected before the pawn is over it. |
| `TUN-TRAVERSE-GAP-PROBE-DEPTH` | 10.0 | m | 9.0–14.0 | How deep the downward probes look. **At least `TUN-TRAVERSE-CLIMB-MAX-HEIGHT`** (invariant §17.24): anything you can climb up, you can fall down, and a fall the probes cannot see is a fall the game cannot plan. It was 5.0 until 2026-08-13, which is shorter than MAP-VETRAIO's 8.5 m façades — so the roof-to-street drop that `TUN-TRAVERSE-DROP-STAGGER` was written for was the one drop that never measured, and the planner substituted the probe depth for the missing distance and set the pawn down in mid-air. Finding nothing is still the game refusing to answer; **it is not licence to invent a landing.** |
| `TUN-TRAVERSE-GAP-PROBE-STEP` | 0.4 | m | 0.2–0.8 | Spacing of the downward probes marching out to `TUN-TRAVERSE-GAP-MAX`. This is the resolution at which a landing edge is found: coarser and a narrow ledge across a gap is missed, finer and it costs raycasts every frame on every pawn. |

### 2.3 Feel budget

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-FEEL-INPUT-TO-ANIM-MAX` | 80 | ms | 50–100 | Hard ceiling on input-to-visible-response, measured locally with prediction. Above ~100 ms players report the character as "floaty" and stop trusting close-range timing — fatal in a game decided at 2.5 m. |
| `TUN-FEEL-MAX-COMMIT` | 1.4 | s | — | No unskippable animation may exceed this. The kill (`TUN-KILL-ANIM-DURATION`) is exactly at the ceiling and is the only thing allowed there. In the Unreal build a kill is a scene of 2.6 s (ADR-0036), the one exception. |

---

## 3. Suspicion — `SYS-SUSPICION`

### 3.1 Scale and decay

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-SUSPICION-MAX` | 100.0 | pts | — | Fixed scale. Every source is expressed as a fraction of "fully exposed", which makes tuning arguments comparable. |
| `TUN-SUSPICION-MIN` | 0.0 | pts | — | Clamped floor. |
| `TUN-SUSPICION-DECAY-BASE` | 8.0 | /s | 6–12 | Full 100 → 0 in 12.5 s of civilian behaviour. Long enough that a mistake has consequences you must live with; short enough that a match is not ruined by one bad five seconds. |
| `TUN-SUSPICION-DECAY-SPEED-CEILING` | 2.2 | m/s | — | Decay applies only at or below this speed — i.e. Idle, blend-walk and stroll. Equals `TUN-SPEED-STROLL`. This single threshold *is* the game's thesis: below it you recover, above it you spend. (ASM-0008) |
| `TUN-SUSPICION-DECAY-DELAY` | 0.6 | s | 0.3–1.2 | Grace period after the last gain before decay resumes. Prevents a player from tapping sprint repeatedly and paying almost nothing. |

### 3.2 Continuous sources

Applied per tick while the condition holds. Additive (ASM-0018).

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-SUSPICION-GAIN-SPRINT` | 25.0 | /s | 20–32 | **Noticed** in 1.2 s, **Exposed** in 2.8 s. Sprinting is a 3-second budget, not a movement mode. This is the single most important number in the game. |
| `TUN-SUSPICION-GAIN-RUN` | 14.0 | /s | 10–18 | **Noticed** in 2.1 s. Run is the "I need to be somewhere" speed: usable for a street's length, not a plaza's. (ASM-0007) |
| `TUN-SUSPICION-ROOF-HEIGHT` | 6.0 | m | 4.0–8.0 | World height at or above which a pawn counts as being on the rooftop stratum, and so pays `TUN-SUSPICION-GAIN-ROOF`. Sits between MAP-VETRAIO's balcony (3.5 m) and roof (8.5 m) strata, so a balcony is free and a roof is not. **Absolute, and that only works while the street stratum is flat at y = 0** — a map with varying ground level needs real stratum data in `MapData` instead. |
| `TUN-SUSPICION-GAIN-ROOF` | 18.0 | /s | 14–24 | Being on the rooftop stratum at all, regardless of speed. **Noticed** in 1.7 s — which is 30/18, the toll *alone*: decay does not run up there, or the same figure would be 3.0 s. A roof is not somewhere you recover slowly, it is somewhere you do not recover. Roofs are fast and empty; a civilian is never up there. This is what stops the roofs from being strictly better. |
| `TUN-SUSPICION-GAIN-CLIMB` | 12.0 | /s | 8–16 | While actively climbing. Lower than roof-presence because a climb is brief and sometimes necessary; the roof you arrive at is what really costs. |
| `TUN-SUSPICION-GAIN-OPEN` | 0.0 | /s | 0–9 | **0.0 since 2026-09-15 (ADR-0020): walking alone costs nothing, as it costs nothing in the reference.** It was 6.0 — *Noticed in 5 s of standing alone, Exposed in 11.7 s* — described as the mechanic that makes an empty plaza a danger zone; reported from the controls as *already Exposed from walking without a group*, and the reference has no such source: its detection moves only on high-profile actions in the other player's sight. The condition survives (`SuspicionSources.of` reads this value and lists the bit only while it pays), so restoring the number restores the rule. See §19. |
| `TUN-SUSPICION-OPEN-RADIUS` | 6.0 | m | 4–9 | "Alone" means no NPC within this radius. Tuned against the crowd-pocket module spacing so that the designed pockets reliably suppress it and the designed empty spaces reliably do not. **Still live while its gain is 0** (ADR-0020): `SpatialHash` sizes its cells from it and `SYS-SUSPICION` still answers the nearest-NPC query against it. |
| `TUN-SUSPICION-GAIN-WHISPERBOLT-WINDUP` | — | — | — | Not a gain — `ABIL-WHISPERBOLT` **forces** the Exposed tier for its wind-up. See §8.2. |

### 3.3 Instant sources (impulses)

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-SUSPICION-GAIN-NPC-BUMP` | 15.0 | pts | 10–22 | Half the way to Noticed for one collision. Bumping is how a careless player betrays themselves in a crowd, and it is also what makes moving *through* a dense pocket a skill rather than a shortcut. |
| `TUN-SUSPICION-GAIN-NPC-BUMP-COOLDOWN` | 0.8 | s | 0.5–1.5 | Minimum interval between bump impulses, so one bad shove into a group is not five stacked charges. |
| `TUN-SUSPICION-GAIN-LOUD-ABILITY` | 40.0 | pts | 30–50 | Applied by `ABIL-CINDERFALL` and `ABIL-LUNGE`. From Anonymous, one loud ability puts you at 40 — **Noticed** immediately, and 5 s of walking to clear. Loud abilities cost your cover, which is exactly the trade they are for. |
| `TUN-SUSPICION-GAIN-FAILED-KILL` | 30.0 | pts | 20–40 | A whiffed or interrupted kill. You lunged at someone and it did not land: everyone watching now knows what you are. |
| `TUN-SUSPICION-GAIN-WITNESSED-KILL` | 25.0 | pts | 15–35 | Applied to the *killer* if any other **player** had line of sight at the moment of initiation. The reason a kill in a theatre space is riskier than a kill in an alley — and the mechanic that makes theatre spaces matter. |

### 3.4 Tiers

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-SUSPICION-TIER-NOTICED` | 30.0 | pts | 25–40 | Entry to **Noticed**. At 30, the player who holds you as a contract sees a faint tint on you. Set at 30 % so that a single instant impulse (bump, 15) does not cross it from zero, but two do. |
| `TUN-SUSPICION-TIER-EXPOSED` | 70.0 | pts | 60–80 | Entry to **Exposed**. Hard silhouette to your pursuer, free Compass lock, and your prey is warned. 70 is reachable from Anonymous by ~2.8 s of sprinting or one loud ability plus one bump plus a second of running. |
| `TUN-SUSPICION-HYSTERESIS` | 5.0 | pts | 3–10 | A tier is exited 5 points below the threshold that entered it. Prevents strobing at the boundary. A flickering tint is not merely ugly — it is an unreliable information channel, and the game is made of information channels. (ASM-0009) |

### 3.5 Blend actions — `SYS-BLEND`

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-BLEND-CRUSH-TIME` | 1.2 | s | 0.8–2.0 | Time from blend entry to suspicion 0, linear from the current value. Long enough that you cannot blend *during* a chase to erase it; short enough that pre-emptive blending is reliably rewarded. |
| `TUN-BLEND-ENTRY-TIME` | 0.35 | s | 0.2–0.6 | Time to physically enter the blend (sit, step into the group, climb into the cart). You are vulnerable and visibly transitioning during it. |
| `TUN-BLEND-EXIT-TIME` | 0.30 | s | 0.2–0.5 | Time to leave. Slightly shorter than entry: escaping a blend under threat must not feel like a trap. |
| `TUN-BLEND-GROUP-JOIN-RADIUS` | 2.5 | m | 2.0–3.5 | How close you must be to a walking group to join it. Matches `TUN-KILL-RANGE` deliberately — the distance at which you can join a group is the distance at which you can be killed in it. |
| `TUN-BLEND-GROUP-SLOT-TOLERANCE` | 0.8 | m | 0.5–1.2 | How far you may drift from your formation slot before the blend breaks. |
| `TUN-BLEND-FOLLOW-GAIN` | 2.0 | /s | 1.0–4.0 | **Added 2026-10-09 (US-0107).** How hard a walking group walks a hands-off player back to their slot: a slot 0.4 m away asks for 0.8 m/s on top of the group's pace. Too low and a corner drags the player toward the edge of `TUN-BLEND-GROUP-SLOT-TOLERANCE`; too high and the figure jerks in the procession. Measured at 2.0: at most 0.08 m from the slot round a corner. **Ours.** |
| `TUN-BLEND-FOLLOW-DEADBAND` | 0.05 | m/s | 0.02–0.2 | **Added 2026-10-09 (US-0107).** Below this wanted speed a carried player stands rather than shuffles on a slot that has stopped. **Ours.** |
| `TUN-BLEND-FOLLOW-HEADROOM` | 0.9 | × | 0.7–0.95 | **Added 2026-10-09 (US-0107).** The share of `TUN-SPEED-STROLL` a carried player may use to catch up. **Below 1 by its range, because `TUN-BLEND-BREAK-ON-SPEED` equals stroll** and the catching up must never break the blend it serves. **Ours.** |
| `TUN-BLEND-POCKET-MIN-NPC` | 4 | count | 3–6 | Minimum NPCs within `TUN-BLEND-POCKET-RADIUS` for a standing blend to be valid. Four is the smallest number that reads as "a group" rather than "some people". |
| `TUN-BLEND-POCKET-RADIUS` | 3.5 | m | 2.5–5.0 | The radius in which those NPCs must stand. |
| `TUN-BLEND-BREAK-ON-DAMAGE` | true | bool | — | Being hit or stunned always breaks a blend. |
| `TUN-BLEND-BREAK-ON-SPEED` | 2.2 | m/s | — | Exceeding stroll breaks any blend. Equals `TUN-SPEED-STROLL`. |
| `TUN-BLEND-PROP-CAPACITY` | 1 | count | 1–2 | Players per concealment prop (hay cart, well, wardrobe). One, so that a prop is a *claimable* resource and a second player arriving is a real problem. |
| `TUN-BLEND-PROP-EXIT-VULN` | 0.5 | s | 0.3–0.8 | Window after leaving a prop during which you cannot re-enter it. Prevents door-flickering to dodge a kill. |
| `TUN-BLEND-SCORE-GRACE` | 1.0 | s | 0.5–1.5 | You may initiate a kill up to 1.0 s after leaving a blend and still earn `SCORE-BLENDED`. This is what makes the blend-then-strike play legible and reliable rather than frame-perfect. |

---

## 4. The Compass — `SYS-COMPASS`

### 4.1 Range and pulse

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-COMPASS-RANGE-MAX` | 60.0 | m | 45–80 | Half the map's width. Beyond this the Compass shows the slowest pulse and no more; the contract is "somewhere over there". 60 m guarantees that on a 120 m map you are almost never *without* signal, so the hunt never stalls. |
| `TUN-COMPASS-PULSE-MAX` | 0.90 | s | 0.7–1.2 | Pulse period at maximum range. Slow enough to be background, present enough to be felt. |
| `TUN-COMPASS-PULSE-MIN` | 0.15 | s | 0.10–0.25 | Pulse period at zero distance. 6.7 Hz — fast enough to read as urgency rather than rhythm. This is the sound of the last three metres. |
| `TUN-COMPASS-PULSE-EXP` | 2.2 | × | 1.6–3.0 | Curve shape. See §4.2 for the formula and the sampled table. (ASM-0011) |

### 4.2 The distance → pulse curve

```
normalised   t      = clamp(distance / TUN-COMPASS-RANGE-MAX, 0.0, 1.0)
pulse period p(d)   = TUN-COMPASS-PULSE-MIN
                    + (TUN-COMPASS-PULSE-MAX - TUN-COMPASS-PULSE-MIN)
                    * pow(t, 1.0 / TUN-COMPASS-PULSE-EXP)
pulse rate          = 1.0 / p(d)
```

The reciprocal exponent is the point: `pow(t, 1/2.2)` is **flat far away and steep close in**,
which is the requested ease-in. Sampled:

| Distance (m) | Period (s) | Rate (Hz) | Change in rate vs. previous row |
|---|---|---|---|
| 60 | 0.900 | 1.11 | — |
| 50 | 0.840 | 1.19 | +7 % |
| 40 | 0.774 | 1.29 | +8 % |
| 30 | 0.697 | 1.43 | +11 % |
| 25 | 0.654 | 1.53 | +7 % |
| 20 | 0.605 | 1.65 | +8 % |
| 15 | 0.549 | 1.82 | +10 % |
| 10 | 0.482 | 2.07 | +14 % |
| 5 | 0.392 | 2.55 | +23 % |
| 2 | 0.310 | 3.23 | +27 % |
| 1 | 0.267 | 3.75 | +16 % |
| 0 | 0.150 | 6.67 | +78 % |

**Read the right-hand column.** From 60 m to 20 m the rate creeps up by about 8 % per
10 m — you can feel it, but slowly. Inside 10 m each step adds 15–25 %, and the final
approach nearly doubles it. The rate at 15 m (1.82 Hz) is 41 % faster than at 40 m
(1.29 Hz); the rate at 1 m is **triple** the rate at 40 m. That asymmetry is the whole
design requirement, expressed as a curve.

### 4.3 Direction cone

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-COMPASS-CONE-HALFWIDTH` | 12.0 | deg | 8–20 | The rendered arc's half-width **at `TUN-COMPASS-RANGE-MAX`**, where the arc is narrowest. It widens inward to a whole ring at `TUN-COMPASS-CONE-FULL-RADIUS` — the two ends anchor the curve between them, so this value keeps meaning exactly what it says. Held at a **fixed** angle instead, as it was until 2026-08-27, the arc shrank to **1.06 m wide at the 2.85 m a kill lands from**, which is narrower than two people side by side: it would have named the body it says it never names. (ASM-0012) |
| `TUN-COMPASS-CONE-FULL-RADIUS` | 20.0 | m | 6–24 | Where the arc becomes a **whole ring** and the Compass stops saying *which way*, saying only *here, somewhere*. **Derived, not chosen: it equals `TUN-COMPASS-LOCK-RANGE`** — invariant 33 — whose own rationale is that a lock *"always means 'I am in the same space as them'"*. That is exactly the sentence the ring needs, so the two are one boundary a player learns once: **outside it the instrument points, inside it you look, and looking is what the lock is for.** Reference semantics: *"when you're looking at a complete circle, you know that your target is within range"* — within **engagement** range, not touching. **Widened twice on the same day, both times at the controls**: 4.0 m derived from the half-width alone, then 6.0 m at `TUN-SUSPICION-OPEN-RADIUS`, both judged as having to stand on top of the contract. |
| `TUN-COMPASS-CONE-WOBBLE` | 4.0 | deg | 0–8 | Deterministic slow drift of the cone's centre, seeded per contract so it is a stable property of this hunt rather than a per-frame lie. |
| `TUN-COMPASS-CONE-WOBBLE-PERIOD` | 3.1 | s | 2–6 | Wobble period. Non-integer and prime-ish so it does not visibly sync with the pulse. |
| `TUN-COMPASS-UPDATE-RATE` | 30 | Hz | — | Matches the server tick. The Compass never contains information newer than the simulation. |
| `TUN-COMPASS-VERTICAL-THRESHOLD` | 2.0 | m | 1.5–3.0 | How far above or below the hunter the contract must be for the Compass to say **up** or **down** (US-0105, ADR-0024). Above anything a pawn vaults — the market stalls are 0.9 m — and below the first stratum, the balcony at 3.5 m, so *up* means *another level*, not *a step*. **Ours rather than the reference's**: its compass says up and down, and no source gives the height at which it starts to. A direction and never a height: the Compass still holds no metres, and the reading is one of three values. |

**The curve between the two anchors is derived and is deliberately not a tunable.** It is
`180 ° × (TUN-COMPASS-CONE-FULL-RADIUS / d) ^ p`, where `p` is whatever makes it pass through
both ends: `ln(HALFWIDTH / 180) / ln(FULL-RADIUS / RANGE-MAX)`, which is **2.465** at the shipped
values. A third number here could be set to something the first two contradict.

The shape is the pulse curve's own (§4.2) — **flat over the long approach, steep at the end**:

| Distance | 60 m | 50 m | 45 m | 40 m | 35 m | 30 m | 25 m | 20 m |
|---|---|---|---|---|---|---|---|---|
| Half-width | 12.0° | 18.8° | 24.4° | 32.6° | 45.3° | 66.3° | 103.8° | **180°** |


### 4.4 Lock

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-COMPASS-LOCK-CONE` | 25.0 | deg | 18–35 | Total facing cone (±12.5°) within which the contract must sit for the lock arc to fill. Narrow: locking is *aiming your attention*, and you cannot do it while scanning. |
| `TUN-COMPASS-LOCK-RANGE` | 20.0 | m | 15–28 | Maximum lock distance. Inside a third of Compass range, so a lock always means "I am in the same space as them". |
| `TUN-COMPASS-LOCK-FILL-TIME` | 1.6 | s | 1.0–2.5 | Time to fill the arc with an unbroken view. Deliberately longer than one NPC stride cycle, so incidental gaps in a walking group cannot complete a lock — you need a genuinely clear line. (ASM-0013) |
| `TUN-COMPASS-LOCK-DECAY-RATE` | 1.4 | × | 1.0–3.0 | Multiplier on the rate at which a partial lock drains when the conditions break. 1.4× means a broken lock is lost faster than it was gained, so peeking repeatedly is worse than committing once. |
| `TUN-COMPASS-LOCK-REQUIRES-LOS` | true | bool | — | Line of sight is mandatory, evaluated server-side. Never trust the client's view. |
| `TUN-COMPASS-REVEAL-DURATION` | 1.5 | s | 1.0–2.5 | How long a completed lock highlights the contract's silhouette. Long enough to start moving toward them; short enough that you must re-acquire, so a lock is not a permanent tag. |
| `TUN-COMPASS-REVEAL-COOLDOWN` | 4.0 | s | 2–8 | Minimum interval between reveals on the same contract, so a hunter cannot chain-lock a target into permanent visibility. |

### 4.5 The prey warning

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-COMPASS-WARN-RADIUS` | 15.0 | m | 10–22 | Your Compass flashes red when your **pursuer** is within this radius *and* at least **Noticed**. This is the prey's only warning and the reason recklessness is self-defeating. |
| `TUN-COMPASS-WARN-MIN-TIER` | 30.0 | pts | — | The tier threshold that triggers the warning. Equals `TUN-SUSPICION-TIER-NOTICED`. An **Anonymous** pursuer produces no warning at any distance — patience really does buy invisibility. |
| `TUN-COMPASS-WARN-DURATION` | 1.2 | s | 0.8–2.0 | How long the flash and audio sting persist after the condition ends. |
| `TUN-COMPASS-WARN-COOLDOWN` | 2.5 | s | 1.5–5.0 | Re-trigger interval, so a pursuer hovering at the tier boundary does not produce a strobe. |
| `TUN-COMPASS-WARN-GIVES-DIRECTION` | true | bool | — | **The warning carries a bearing and a distance bucket.** Amended 2026-08-26 (ADR-0013) from `false`, for reference fidelity: the reference marks a revealed pursuer on the compass with direction and range. It still tells you nothing about *who* — a marker on a bearing, never an identity — and the tier gate is unchanged, so a competent hunter produces no marker at all. The superseded argument is preserved in GDD-01 Law 5. |

---

## 5. The kill — `SYS-KILL`

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-KILL-RANGE` | 2.5 | m | 2.0–3.2 | Conversational distance. You must be close enough that standing there is itself a commitment, and close enough that the victim could have looked at you. |
| `TUN-KILL-FACING-CONE` | 60.0 | deg | 45–90 | Total cone (±30°) the killer must face within. Generous enough that camera wobble does not eat a kill; tight enough that you cannot kill someone beside you. The victim's facing is **irrelevant** — killing someone facing away from you is the intended patient play. (ASM-0010) |
| `TUN-KILL-ANIM-DURATION` | 1.4 | s | 1.2–1.8 | The committed animation. The killer is fully visible and cannot act. This is the price of every kill and the reason a kill in the open is a bad idea even when it works. Sits exactly at `TUN-FEEL-MAX-COMMIT`. |
| `TUN-KILL-ANIM-CANCEL-WINDOW` | 0.0 | s | — | Zero. There is no cancel. Commitment is the mechanic. |
| `TUN-KILL-VALIDATION-GRACE` | 0.35 | m | 0.2–0.6 | Server-side range tolerance on top of `TUN-KILL-RANGE`, applied after lag-compensated rewind. Absorbs residual netcode error so a legitimate kill is not denied by 4 cm. |
| `TUN-KILL-CONTEST-WINDOW` | 0.4 | s | 0.25–0.6 | Two initiations on the same victim inside this window are contested; the earlier **server** timestamp wins. |
| `TUN-KILL-CONTEST-STAGGER` | 1.5 | s | 1.0–2.5 | The loser of a contest is staggered. Not stunned: no points to anyone, no lockout. Losing a race should cost tempo, not the match. |
| `TUN-KILL-INVALID-TARGET-PENALTY` | true | bool | — | Pressing kill on a valid-range non-contract player applies `TUN-SUSPICION-GAIN-FAILED-KILL` and plays the whiff animation. You cannot safely test whether a stranger is your contract. |
| `TUN-KILL-CORPSE-SPAWN-DELAY` | 0.9 | s | — | Point within the kill animation at which the corpse and its `SYS-CORPSE` information object appear. Aligned to the animation's contact frame. |
| `TUN-KILL-SCENE-DURATION` | 2.6 | s | 2.0–3.0 | **The Unreal build only (ADR-0036); the Godot build keeps the two rows above.** How long both are held in the scene a kill is there. Measured on the reference: 2.1–2.9 s. |
| `TUN-KILL-SCENE-CONTACT` | 1.1 | s | 0.6–1.4 | **The Unreal build only (ADR-0036).** When the blade arrives in every one of those scenes: the kill is told and paid then. The clips are made to it by `tools/blender/slayings.py`, so it moves only together with them. Measured on the reference: 0.6–1.1 s after the press. |
| `TUN-KILL-LEAP-RANGE` | 8.0 | m | 5.0–10.0 | **The Unreal build only (ADR-0039).** How far off, through the air, somebody may stand who is leapt at from above. It counts from `TUN-SCORE-FROMABOVE-HEIGHT` on: whoever is that far below can be leapt at, and every such leap earns that bonus. Nearer the ground `TUN-KILL-RANGE` holds. Seen in the reference: about 8 m. |

---

## 6. Stun — `SYS-STUN`

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-STUN-RANGE` | 3.0 | m | 2.5–4.0 | Slightly longer than `TUN-KILL-RANGE`. Deliberate: the prey's reach must exceed the hunter's, so a hunter who closes to kill range has already entered stun range. Recklessness is punished by geometry before it is punished by scoring. |
| `TUN-STUN-FACING-CONE` | 120.0 | deg | 90–180 | Wide (±60°). You are turning in panic; the game must not require precision from a player who has just been startled. |
| `TUN-STUN-MIN-TIER` | 0.0 | pts | — | **0.0 since 2026-10-01 (ADR-0022 A, owner decision of 2026-09-25): any pursuer can be stunned, as in the reference.** It was 30.0 — the pursuer had to be at least **Noticed**, so an Anonymous hunter could not be stunned, *"patience is genuinely safe"*. Reported from the controls as *"my pursuer can only be stunned with the smoke grenade"*. What protects a patient hunter now is that the prey must pick them out of the crowd and a wrong press is penalised. Neutralised rather than removed: restoring 30.0 restores the gate in one edit. |
| `TUN-STUN-FREEZE` | 4.0 | s | 3.0–6.0 | The hunter is frozen and helpless. Four seconds is long enough to walk away, blend, and be gone. It must feel catastrophic. |
| `TUN-STUN-LOCKOUT` | 12.0 | s | 8–18 | The stunned hunter cannot re-initiate on that specific target for this long. Without it, stun merely delays the kill by four seconds and is not counterplay at all. |
| `TUN-STUN-FORCES-EXPOSED` | true | bool | — | The stunned hunter is set to `TUN-SUSPICION-MAX` and held at **Exposed** for `TUN-STUN-FREEZE`. Everyone nearby now knows what they are. |
| `TUN-STUN-SCORE` | **200** | pts | 75–250 | **Twice `SCORE-CONTRACT`, and the reference's own number** (2026-09-03, ADR-0018). Successfully defending yourself outscores the cheapest thing a hunter can do and loses to their best — the statement that defence is a scoring strategy, not a survival tax. |
| `TUN-STUN-ANIM-DURATION` | 0.7 | s | 0.5–1.0 | The stunner's own commitment. Half the kill animation: defence is faster than offence. |
| `TUN-STUN-INVALID-STAGGER` | 2.0 | s | 1.5–3.5 | Stunning a non-pursuer: zero points and this stagger. Longer than `TUN-STUN-ANIM-DURATION` so flailing is strictly worse than doing nothing. |
| `TUN-STUN-INVALID-SUSPICION` | 20.0 | pts | 10–30 | And you look ridiculous doing it. Stops "stun everyone who comes near" from being free. |
| `TUN-STUN-COOLDOWN` | 3.0 | s | 2–6 | Minimum interval between stun attempts by the same player. Anti-spam backstop. |
| `TUN-STUN-VS-LUNGE-WINDOW` | true | bool | — | A player mid-`ABIL-LUNGE` is stunnable for the entire dash. The dash is loud and telegraphed; it must lose to a prepared defender. |

---

## 7. Contracts and respawn — `SYS-CONTRACT`, `SYS-SPAWN`

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-CONTRACT-REASSIGN-DELAY` | 3.0 | s | 2–5 | After a successful kill, the delay before a new contract is issued. A breath: it converts a kill from a link in a chain into a moment. Also covers the kill animation's tail. |
| `TUN-CONTRACT-ANTI-REPEAT-DEPTH` | 1 | count | 1–3 | The reassignment algorithm avoids handing you the same contract you just had, to this depth of history, *where a valid alternative exists*. Prevents the two-player death spiral. |
| `TUN-CONTRACT-MIN-CYCLE-LENGTH` | 3 | count | — | Below three living players the cycle degenerates to a mutual duel. At 2 players the game issues mutual contracts and flags the match as degenerate in telemetry. |
| `TUN-CONTRACT-REPAIR-DEBOUNCE` | 0.25 | s | 0.1–0.5 | Multiple deaths/disconnects within this window are repaired in one pass, so a double kill does not produce two conflicting cycle rebuilds. |
| `TUN-RESPAWN-DELAY` | 5.0 | s | 3–8 | Long enough to punish death, short enough not to bench a player. On an 8-minute clock, five deaths costs 25 s — noticeable, not ruinous. |
| `TUN-RESPAWN-MIN-DIST-FROM-KILLER` | 40.0 | m | 25–60 | One third of the map diagonal. Far enough that instant revenge is not the default; near enough that the map does not feel teleported through. Falls back to the farthest available point if unsatisfiable — a spawn system that can fail is a crash waiting for a playtest. (ASM-0014) |
| `TUN-RESPAWN-MIN-DIST-FROM-ANY-PLAYER` | 12.0 | m | 8–20 | Secondary constraint: never spawn inside someone's kill range. |
| `TUN-RESPAWN-INVULN` | 1.0 | s | 0.5–2.0 | Brief spawn protection. Just enough to orient. Long enough to be abusable would be worse than none. |
| `TUN-RESPAWN-SUSPICION` | 0.0 | pts | — | You respawn Anonymous. Death wipes the slate; the punishment is the 5 s and the lost streak, not a lingering handicap. |
| `TUN-SPAWN-POINT-COUNT` | 6 | count | 6–8 | One per player at maximum count, so a full simultaneous respawn is always satisfiable. |
| `TUN-PURSUIT-DURATION` | 10.72 | s | 8–16 | **Added 2026-08-29 (US-0097, ADR-0014).** How long a chase survives with no sight of the prey. **Derived, not chosen**: `TUN-COMPASS-WARN-RADIUS` ÷ `TUN-SPEED-BLENDWALK` = 15.0 / 1.4, so the chase ends at the moment the prey *could have walked out of warning range at civilian speed*. Escaping therefore never requires running — design law 1 expressed as a duration rather than asserted about one. **US-0097 proposed 10.7 and invariant 34 refused it on its first run**: the quotient is 10.7143, so 10.7 asks the prey for **1.402 m/s** — fractionally faster than a blend walk, in exactly the direction the invariant exists to forbid. Rounded *up* to two decimals rather than the epsilon widened, because widening it would be weakening the check to fit a rounded number. |
| `TUN-PURSUIT-SIGHT-RANGE` | 25.0 | m | 16–40 | How far a hunter can be and still keep a chase alive by looking. Must exceed `TUN-COMPASS-WARN-RADIUS` 15 m (invariant 35), or a chase could not be sustained at the range it opens at — the hunter would lose it while standing exactly where it began. |
| `TUN-PURSUIT-SIGHT-CONE` | 90.0 | deg | 60–120 | Full angle. Wider than `TUN-KILL-FACING-CONE` 60° and far wider than `TUN-COMPASS-LOCK-CONE` 25°: **you can see somebody without staring at them.** Being the widest of the three is also what lets the pursuit test ride the Compass lock's existing raycast rather than spending its own (invariant 36). |
| `TUN-PURSUIT-CLOSECALL-RADIUS` | 10.0 | m | 3–12 | **5.0 → 10.0 on 2026-12-29 (ADR-0032), the reference's own distance.** How near the hunter must still be when the bar empties for `SCORE-CLOSECALL` to fire. It was 5.0, inside `TUN-STUN-RANGE` 3.0 × 1.5 — near enough that the prey could have been reached, so the bonus pays for escaping *under pressure* rather than for having walked away early. |

---

## 8. Abilities — `SYS-ABILITY`

Shared rules first, then per ability. Cooldowns are authoritative on the server and start at
**activation**, not at effect end.

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-ABILITY-SLOTS-ACTIVE` | 2 | count | 2–2 | Two actives. Fixed for MVP: three would make loadout reading (a core skill) too high-dimensional to learn in one session. |
| `TUN-ABILITY-SLOTS-PASSIVE` | 1 | count | 1–1 | One passive. |
| `TUN-ABILITY-LOCK-AT-MATCH-START` | true | bool | — | Loadouts are immutable for the match, including across deaths, so kit knowledge is durable. (ASM-0015) |
| `TUN-ABILITY-GLOBAL-COOLDOWN` | 0.5 | s | 0.3–1.0 | Minimum interval between any two ability activations. Prevents ability-chaining combos that no victim can read. |
| `TUN-ABILITY-INPUT-BUFFER` | 0.20 | s | 0.1–0.3 | Ability input pressed this long before it becomes legal is queued. |

### 8.1 `ABIL-CINDERFALL` — the cloud that catches

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-CINDERFALL-COOLDOWN` | 45.0 | s | 35–60 | Roughly once per 90-second hunt cycle. Since ADR-0023 the cloud is escape and ambush in one pot, and this is what keeps the ambush rare. *Was: "It is an escape, not a tool."* |
| `TUN-CINDERFALL-CAST-TIME` | 0.45 | s | 0.3–0.7 | The wind-and-throw. Short enough to be a panic button, long enough to be a visible tell. **Read for the first time at US-0067** — the pipeline began every effect on the press tick until then, so this value was an animation length and nothing else. It is now the gap between the tell going out and the cloud existing, which is the window design law 3 asks for. **A caster killed during it drops no cloud**; nothing else interrupts a cast. |
| `TUN-CINDERFALL-THROW-RANGE` | 0.0 | m | 0–12 | **0.0 since 2026-09-03 (ADR-0013): the cloud bursts on the caster and cannot be placed ahead.** It was 8.0, described as *"placing it ahead is the aggressive use; at your feet is the escape"* — and the reference has no throw at all, deploying at the player's own feet; the *sequel* added throwing. GDD-04 §3.1's *Why it exists* row is the escape reading, so the aggressive use was the half that diverged. The ID stays live rather than deprecated: `AbilityRules.reach_of` still reads it, and restoring the sequel's throw is this one value. |
| `TUN-CINDERFALL-RADIUS` | 5.0 | m | 4–7 | Twice `TUN-KILL-RANGE`. Covers a doorway or an alley mouth, not a plaza. |
| `TUN-CINDERFALL-DURATION` | 6.0 | s | 3–6 | **Since ADR-0023 (US-0104) this is also how long a caught figure is held**: the cloud catches everyone in it but the caster, including late entrants, until it ends, which at 6.0 s is longer than a pressed stun (`TUN-STUN-FREEZE` 4.0). Put back to the owner as ADR-0023 C. *Was: "long enough to break a lock and leave" — a cloud blocks no lock since ADR-0023.* Short enough that it cannot be used to camp a corner. **4.0 → 6.0 on 2026-09-03, judged at the controls** once the cloud became self-centred (`TUN-CINDERFALL-THROW-RANGE` 0.0) — four seconds of cover you are standing in is not four seconds of cover you threw. **A deliberate divergence, ruled by the owner**: the reference's smoke is 3 s base and 4 s upgraded, so this is 1.5× its best. It is the **top of the band**, so the next increase needs an ADR rather than a value. |
| `TUN-CINDERFALL-BLOCKS-LOS` | false | bool | — | **false since ADR-0023 (US-0104), neutralised rather than removed.** Was true: blocked line of sight for detection, Compass lock, and `SCORE-FOCUS` accumulation. The reference's cloud guarantees a Focus kill, which a line-of-sight block could never allow. |
| `TUN-CINDERFALL-BLOCKS-KILL` | false | bool | — | **false since ADR-0023 (US-0104), neutralised rather than removed.** Was true: no kill could be *initiated* inside the radius, by anyone, including the caster, *"otherwise it becomes an offensive tool for forcing blind kills."* In the reference *cloud, then kill inside it* is the ability's main use, and the victim, coughing inside it, is the one who sees it coming. |
| `TUN-CINDERFALL-SUSPICION` | 0.0 | pts | — | **0 since ADR-0023 (US-0104); was 40, equal to `TUN-SUSPICION-GAIN-LOUD-ABILITY`.** A recorded reference kill inside the caster's own cloud at arm's length still paid the top stealth rung, and the owner confirmed on 2026-09-25 that using an ability is not high-profile. The Startle wave and the crack remain its honest cost. |
| `TUN-CINDERFALL-STARTLE-RADIUS` | 9.0 | m | 6–14 | NPCs within this radius **Startle**. The cloud holds everybody around you and simultaneously paints a fleeing-crowd arrow at your position for everyone in the district. This is the ability's honest cost. *Was: "the cloud hides you and …" — it blocks no sight since ADR-0023.* |
| `TUN-CINDERFALL-TELL-AUDIO-RADIUS` | 25.0 | m | 18–35 | The crack is audible this far. Promoted from prose in 04_abilities.md § Tell; the audio tell channel must be a tunable like every other number, because design law 3 is enforced by the schema. |

### 8.2 `ABIL-WHISPERBOLT` — thrown blade

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-WHISPERBOLT-COOLDOWN` | 40.0 | s | 30–55 | Slightly shorter than Cinderfall: it is a kill tool with a much higher failure rate. |
| `TUN-WHISPERBOLT-WINDUP` | 1.0 | s | 0.8–1.4 | The whole balance of the ability. One full second during which you are forced **Exposed** and visibly winding up — enough for an alert target to break line of sight or close and stun. |
| `TUN-WHISPERBOLT-RANGE-MIN` | 3.0 | m | 2.5–4.0 | Just outside `TUN-KILL-RANGE`. You cannot use it as a free melee kill. |
| `TUN-WHISPERBOLT-RANGE-MAX` | 12.0 | m | 9–16 | Long enough to reach a rooftop camper from the street below; short enough that it is not a sniping tool. |
| `TUN-WHISPERBOLT-PROJECTILE-SPEED` | 22.0 | m/s | 16–30 | 0.55 s of flight at maximum range — the target has a real, if small, dodge window after release. |
| `TUN-WHISPERBOLT-FORCES-EXPOSED` | true | bool | — | For the full wind-up plus `TUN-WHISPERBOLT-EXPOSED-TAIL`. This is the tell. |
| `TUN-WHISPERBOLT-EXPOSED-TAIL` | 1.5 | s | 1.0–2.5 | Exposed persists after release, hit or miss. You threw a knife in a market; people noticed. |
| `TUN-WHISPERBOLT-SUSPICION-ON-MISS` | 30.0 | pts | — | Equals `TUN-SUSPICION-GAIN-FAILED-KILL`. A miss is a failed kill. |
| `TUN-WHISPERBOLT-REQUIRES-LOS` | true | bool | — | Server-validated at release *and* at impact against the lag-compensated world. |
| `TUN-WHISPERBOLT-TELL-AUDIO-RADIUS` | 30.0 | m | 25–40 | THE LOUDEST TELL IN THE GAME, and the entire balance of the ability. 2.5x Whisperbolt's own 12 m reach, so everyone who could plausibly be the target hears the draw. |

### 8.3 `ABIL-SECONDFACE` — disguise

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-SECONDFACE-COOLDOWN` | 60.0 | s | 45–90 | The longest cooldown in the set. It is the strongest ability, because it attacks the one thing the whole game is built on: identity. |
| `TUN-SECONDFACE-CAST-TIME` | 0.8 | s | 0.6–1.2 | A visible transition — the tell is a brief silhouette morph, readable at 20 m by anyone watching. **Live as of US-0067** even though `ABIL-SECONDFACE` is not: the wind-up is `AbilitySystem`'s rather than each effect's, so US-0069 inherits it. `is_effect_active` answers **false** during it — a Second Face that has not been put on yet is not a disguise, and `SCORE-MASKED` must not pay for one. |
| `TUN-SECONDFACE-DURATION` | 15.0 | s | 10–22 | Two full Compass hunt cycles. Long enough to cross a plaza and set up; short enough that you cannot wear it as armour. |
| `TUN-SECONDFACE-BREAK-SPEED` | 6.2 | m/s | — | Sprinting breaks it. Equals `TUN-SPEED-SPRINT`. You may run; you may not sprint. |
| `TUN-SECONDFACE-BREAK-ON-HIT` | true | bool | — | Any stun, stagger or kill-attempt against you breaks it. |
| `TUN-SECONDFACE-BREAK-ON-KILL` | true | bool | — | Breaks *after* the kill resolves, so `SCORE-MASKED` still applies. You get paid for the disguised kill, and then everyone sees who you are. |
| `TUN-SECONDFACE-SUSPICION` | 10.0 | pts | 5–20 | Cheap but not free. It is a quiet ability; the cost is the cooldown, not the noise. |
| `TUN-SECONDFACE-PERSONA-SOURCE` | nearest_clone | enum | — | You adopt the persona of the nearest visible NPC clone, not a free choice. Ties the ability to reading the crowd, which is why it exists. Falls back to a random other persona if no clone is visible. |
| `TUN-SECONDFACE-BREAK-TELL-DURATION` | 0.6 | s | 0.4–1.0 | The un-morph is as visible as the morph. Being unmasked in a crowd is an event other players can see. |
| `TUN-SECONDFACE-TELL-AUDIO-RADIUS` | 8.0 | m | 5–12 | A soft cloth rush — deliberately the quietest ability tell, because Second Face's cost is paid in its visual morph. Promoted from prose. |

### 8.4 `ABIL-LUNGE` — committed dash

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-LUNGE-COOLDOWN` | 30.0 | s | 20–45 | The shortest cooldown. It is the weakest ability by expected value and the strongest by desperation value. |
| `TUN-LUNGE-DISTANCE` | 6.0 | m | 4–8 | 2.4× `TUN-KILL-RANGE`. Closes the "they saw me and turned" gap and nothing more. |
| `TUN-LUNGE-SPEED` | 9.0 | m/s | 7–12 | 0.67 s of travel. Faster than sprint, so it genuinely closes; slow enough that a prepared defender can stun it. |
| `TUN-LUNGE-WINDUP` | 0.25 | s | 0.15–0.4 | Short, but present, and audible. The tell. |
| `TUN-LUNGE-STUNNABLE` | true | bool | — | For the entire wind-up and dash. The dash is loud and telegraphed; it must lose to a prepared defender. This is `TUN-STUN-VS-LUNGE-WINDOW`. |
| `TUN-LUNGE-SUSPICION` | 40.0 | pts | — | Equals `TUN-SUSPICION-GAIN-LOUD-ABILITY`. You are Noticed the instant you press it, and if the kill lands you take `SCORE-RECKLESS` unless you were near-clean beforehand. |
| `TUN-LUNGE-AUTO-KILL` | true | bool | — | If the dash passes within `TUN-KILL-RANGE` of the contract **anywhere along its path**, the kill auto-initiates. It is one button, not two, because it is the panic button. **Amended 2026-09-03**: it was *ends within range and cone*, and the cone was degenerate at the distance a dash ends at — 2 degrees of aim error whiffed at a 6 m approach, measured. `KillRules.resolve_swept`. |
| `TUN-LUNGE-WHIFF-STAGGER` | 1.2 | s | 0.8–2.0 | Missing leaves you standing in the open, Noticed, unable to act. |
| `TUN-LUNGE-STARTLE-RADIUS` | 7.0 | m | 5–10 | NPCs scatter from the dash path. You have drawn an arrow to yourself. |
| `TUN-LUNGE-TELL-AUDIO-RADIUS` | 20.0 | m | 14–28 | The shout and footfall carry this far. Promoted from prose. |

### 8.5 Passives

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-PASV-STILLNESS-MULT` | 1.40 | × | 1.2–1.8 | `PASV-STILLNESS`: suspicion decay is 40 % faster while stationary (11.2/s). Full 100 → 0 in 8.9 s instead of 12.5 s. The passive for a player who commits to the thesis. |
| `TUN-PASV-STILLNESS-SPEED-CEILING` | 0.15 | m/s | 0.0–0.5 | "Stationary" means below this. Non-zero so that micro-drift from a walking-group slot does not disable it. |
| `TUN-PASV-COLDREAD-MULT` | 1.30 | × | 1.15–1.6 | `PASV-COLDREAD`: lock arc fills 30 % faster (1.23 s instead of 1.6 s). The offensive passive. |
| `TUN-PASV-SECONDWIND-REDUCTION` | 4.0 | s | 2–6 | `PASV-SECONDWIND`: `TUN-STUN-LOCKOUT` drops from 12 s to 8 s for this player. Explicitly does **not** reduce `TUN-STUN-FREEZE` — being stunned must always be catastrophic in the moment; the passive only shortens the exile afterwards. |

---

## 9. Crowd — `SYS-CROWD`, `SYS-NPC-AI`

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-CROWD-COUNT-MIN` | 60 | count | 60–60 | Absolute floor. Below 60 on a 120 × 120 m map the district reads as abandoned — and nobody has anywhere to blend, which turns the game into a shooter. (It used to read *`TUN-SUSPICION-GAIN-OPEN` applies almost everywhere*; that gain is 0 since ADR-0020, and the floor stands on the blend argument alone.) |
| `TUN-CROWD-COUNT-MAX` | 90 | count | 90–90 | Absolute ceiling, set by `TUN-PERF-CROWD-BUDGET`. |
| `TUN-CROWD-COUNT-DEFAULT-6P` | 78 | count | 66–90 | The 6-player default. Chosen as 48 clones (4 personas × 12) + 30 filler. |
| `TUN-CROWD-COUNT-DEFAULT-4P` | 66 | count | 60–78 | The 4-player default: 40 clones (4 × 10) + 26 filler. Fewer players need fewer clones for the same per-player anonymity, and the saved budget goes to frame time. See [`../10_gdd/07_balance.md`](../10_gdd/07_balance.md) §7. |
| `TUN-CROWD-COUNT-DEFAULT-5P` | 72 | count | 63–84 | The 5-player default: 44 clones (4 × 11) + 28 filler. Interpolates the 4P and 6P rows; defined explicitly rather than derived so the 5-player crowd is reviewable in this table like every other number. |
| `TUN-CROWD-CLONES-PER-PERSONA-MIN` | 8 | count | 8–8 | Below 8, a persona's clone population can be locally depleted (all on the far side of the map) and the player wearing it becomes unique. |
| `TUN-CROWD-CLONES-PER-PERSONA-MAX` | 12 | count | 12–12 | Above 12 the crowd starts reading as a police lineup of repeats rather than a city. |
| `TUN-CROWD-CLONE-LOCAL-MIN` | 2 | count | 1–4 | The crowd director maintains at least this many clones of each *in-use* persona within 25 m of each player, **from `CloneParity.grace_seconds()` after that player is placed** — GDD-03 §6.3 rule 3, scoped 2026-08-21, TDD-08 §5.1.5. The grace is **derived and deliberately not a tunable**: one `TUN-CROWD-DIRECTOR-INTERVAL` plus one crossing of `TUN-CROWD-CLONE-LOCAL-RADIUS` at `TUN-CROWD-NPC-SPEED-STROLL`, 19.9 s, because a fourth number here could be set to a value the first three contradict. The opening arrangement is [GDD-05](../10_gdd/05_level_design.md) §2.7 rule 8's. Without this rule the statistical guarantee above fails locally, which is where it matters. |
| `TUN-CROWD-CLONE-LOCAL-RADIUS` | 25.0 | m | 15–40 | **The radius `TUN-CROWD-CLONE-LOCAL-MIN` is counted in.** GDD-03 §6.3 rule 3 and TDD-08 §5.1 both say "within 25 m" and no tunable carried it until US-0047 — the same omission `TUN-CROWD-IDLE-DURATION-MIN/-MAX` had, and the number here is the documents' own. It is a gameplay number rather than a query parameter: it is the distance at which a player can be told apart from the clones around them, so it decides how large a hole in the crowd must be before it counts as one. Larger and local depletion goes undetected until it is severe; smaller and the director re-routes constantly, and visible re-routing is itself the leak. Must not exceed `TUN-NET-NPC-CULL-RADIUS` (invariant §17.29). |
| `TUN-CROWD-DIRECTOR-INTERVAL` | 2.0 | s | 1–5 | How often the crowd director rebalances clone distribution. Slow, because visible re-routing is itself an information leak. |
| `TUN-CROWD-NPC-SPEED-STROLL` | 1.4 | m/s | — | Must equal `TUN-SPEED-BLENDWALK`. |
| `TUN-CROWD-NPC-SPEED-FLEE` | 5.0 | m/s | 4–6 | Startle speed. Below `TUN-SPEED-SPRINT`, so a sprinting player cannot hide inside a startle wave. |
| `TUN-CROWD-GROUP-SIZE` | 4 | count | 3–6 | Walking-group size. Four is the minimum that reads as a group and leaves a joinable slot. |
| `TUN-CROWD-GROUP-COUNT` | 4 | count | 3–6 | Number of walking-group circuits on `MAP-VETRAIO`. |
| `TUN-CROWD-GROUP-SPACING` | 1.3 | m | 1.0–2.0 | Formation slot spacing. Loose enough for a player to slot in without collision-shoving. |
| `TUN-CROWD-IDLE-DURATION-MIN` | 8.0 | s | 5–15 | Shortest time an NPC stands at an idle anchor before strolling on. **The range is GDD-03 §6.1's own "8–25 s"**, which the diagram specified and no tunable carried until US-0040 — the state machine cannot leave Idle without it. Wide because a crowd whose pauses are all the same length reads as a mechanism. |
| `TUN-CROWD-IDLE-DURATION-MAX` | 25.0 | s | 15–40 | Longest such pause. Must exceed the minimum (invariant §17.27). A long tail matters more than the average: a few NPCs standing for twenty seconds is what makes an idle anchor read as a *place* rather than a waypoint, and it is what gives a hiding player somebody to stand beside. |
| `TUN-CROWD-IDLE-GROUP-SIZE-MIN` | 2 | count | 2–2 | Conversation clusters. **Read since 2026-10-04 (US-0103)**: a circle is sized from this pair when its first member arrives; declared since M0 and read by nothing until then. |
| `TUN-CROWD-IDLE-GROUP-SIZE-MAX` | 4 | count | 4–6 | " |
| `TUN-CROWD-CIRCLE-CHANCE` | 0.4 | × | 0–1 | **Added 2026-10-04 (US-0103).** The share of strolls that end in a conversation circle — joining one with a free seat within `TUN-CROWD-CIRCLE-JOIN-RADIUS`, or starting one at the nearest anchor — rather than alone at an anchor. Before it, idle figures stood alone: 0 % of idle NPCs had an idle neighbour. **Ours.** |
| `TUN-CROWD-CIRCLE-JOIN-RADIUS` | 20.0 | m | 10–40 | **Added 2026-10-04 (US-0103).** How near a circle with a free seat must be for a stroller to join it; with none that near, the stroller starts one at its nearest anchor. Measured first without it: members sent across the district arrived after the first had left, and idle figures stood together no more often than before (27 % against 26 %). **Ours.** |
| `TUN-CROWD-CIRCLE-RADIUS` | 0.9 | m | 0.6–1.5 | **Added 2026-10-04 (US-0103).** How far from the anchor a circle's members stand, evenly round it. Close enough that a full circle is a blend pocket (invariant 38). **Ours.** |
| `TUN-CROWD-LEAN-CHANCE` | 0.25 | × | 0–1 | **Added 2026-10-04 (US-0103).** The share of strolls that end at a free stall counter, leaning, or a free bench seat, rather than at an anchor. GDD-03 §6.3 rule 7: clones must occupy every blend action a player can, and before it no NPC ever leaned, so a player leaning was the only figure ever seen at a counter. **Ours.** |
| `TUN-CROWD-STARTLE-DURATION` | 4.0 | s | 3–6 | How long a startled NPC flees. Long enough that the wave is visible from across a plaza — a startle is a public announcement. |
| `TUN-CROWD-STARTLE-RADIUS-VIOLENCE` | 12.0 | m | 8–18 | Startle radius for a kill or stun. |
| `TUN-CROWD-STARTLE-RADIUS-SPRINT` | 5.0 | m | 3–8 | Startle radius for a sprinting player brushing past. Smaller: it is a ripple, not a wave, but it still marks your path. |
| `TUN-CROWD-STARTLE-SPRINT-INTERVAL` | 1.0 | s | 0.5–2.0 | How often the crowd looks for a sprinting player to be startled by. **GDD-03 §6.4's own "evaluated once per second, not per tick"**, which no tunable carried until US-0044. It is a gameplay number rather than a sampling detail: a sprinter crossing a 5 m radius at `TUN-SPEED-SPRINT` is inside it for about 1.6 s, so at this interval they are caught once or twice — the ripple marks the path without every stride firing a fresh wave. Longer and a fast player can cross a crowd unremarked; shorter and sprinting past a market produces one continuous scatter, which reads as a radius rather than as a trail. |
| `TUN-CROWD-STARTLE-PROPAGATION` | 0.4 | × | 0.0–0.7 | A startled NPC startles others within `TUN-CROWD-STARTLE-RADIUS-SPRINT` with this probability, once. Produces a decaying wave rather than a hard-edged circle, which reads as organic and — more usefully — gives the wave a *direction* a distant player can read. |
| `TUN-CROWD-GAWK-DURATION` | 6.0 | s | 4–10 | How long NPCs crowd a corpse. Shorter than `TUN-CORPSE-LIFETIME` so the crowd disperses before the body does, giving two distinct phases of information. |
| `TUN-CROWD-GAWK-RADIUS` | 10.0 | m | 6–15 | Recruitment radius for gawkers. |
| `TUN-CROWD-GAWK-MAX` | 6 | count | 4–10 | Cap on gawkers, so a corpse in a dense pocket does not depopulate the pocket — which would perversely make a kill site *safer* to stand in. |
| `TUN-CORPSE-LIFETIME` | 20.0 | s | 12–30 | How long a corpse persists. It is a deliberate information object: it says "someone died here, recently, and their killer was here 20 seconds ago". |
| `TUN-CORPSE-FADE-TIME` | 1.5 | s | — | Visual dissolve at end of life. |
| `TUN-CROWD-BUMP-PUSH` | 1.2 | m/s | 0.8–2.0 | Impulse applied to an NPC a player collides with. Enough to be visible to onlookers — a bump is an information event, not just a suspicion charge. |
| `TUN-CROWD-ANCHOR-ARRIVE-RADIUS` | 1.2 | m | 0.6–2.5 | How close an NPC must come to its idle anchor to count as arrived. It decides how tightly an idle cluster packs, which is what makes it a gameplay number rather than a navigation one: NPCs arriving within 1.2 m of one anchor stand inside `TUN-BLEND-POCKET-RADIUS` of each other, so an anchor reliably forms a **valid blend pocket**. Larger and a cluster stops reading as a group; smaller and NPCs shove one another for the same 0.35 m of floor. Invariant §17.28. |

---

## 10. Match flow — `SYS-MATCH`

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-LOBBY-MIN-PLAYERS` | 4 | count | 4–4 | Below 4 the contract cycle degenerates (see `TUN-CONTRACT-MIN-CYCLE-LENGTH`). |
| `TUN-LOBBY-MAX-PLAYERS` | 6 | count | 6–6 | The design centre. See ASM-0006. |
| `TUN-LOBBY-COUNTDOWN` | 5.0 | s | 3–10 | From all-ready to match start. Long enough to cancel a misclick, short enough not to be dead air. |
| `TUN-MATCH-DURATION` | 480.0 | s | 420–600 | Eight minutes. Long enough for ~5 hunt cycles per player and for a comeback; short enough that a bad match is cheap and a queue is worth rejoining. |
| `TUN-MATCH-FINALPHASE-DURATION` | 30.0 | s | 20–60 | The **Final Contract** phase. Short and loud. |
| `TUN-MATCH-FINALPHASE-MULT` | 2.0 | × | 1.5–3.0 | Score multiplier during the final phase. 2× makes one good final kill (up to ~1200 pts) able to overturn a moderate deficit, without making the preceding 7:30 irrelevant. Derived in [`BALANCE_MODEL.md`](BALANCE_MODEL.md) §6. |
| `TUN-MATCH-FINALPHASE-WARNING` | 5.0 | s | 3–10 | Warning before the final phase begins, so players can position rather than be ambushed by a rule change. |
| `TUN-MATCH-RESULTS-DURATION` | 25.0 | s | 15–45 | Results screen before returning to lobby. Long enough to read your own bonus breakdown — which is the game's primary teaching moment — and skippable by unanimous input. |
| `TUN-MATCH-TICK-RATE` | 30 | Hz | — | The authority clock for all gameplay. Equals `TUN-NET-SERVER-TICK`. (ASM-0020) |

---

## 11. Scoring — `SYS-SCORE`

All values are pre-multiplier; `TUN-MATCH-FINALPHASE-MULT` is applied at fold time to
events timestamped within the final phase. Derivations are in
[`BALANCE_MODEL.md`](BALANCE_MODEL.md).

| ID | Score event | Value | Unit | Range | Condition & rationale |
|---|---|---|---|---|---|
| `TUN-SCORE-CONTRACT` | `SCORE-CONTRACT` | 100 | pts | 100–100 | Any valid kill on your contract. **The unit of account** — every other value is expressed as a multiple of this, so it is fixed by definition, not tuned. |
| `TUN-SCORE-SILENT` | `SCORE-SILENT` | +200 | pts | 150–250 | Suspicion ≤ 29 (Anonymous) at initiation. **Re-priced 2026-08-26 from +100 (ADR-0013)** to the reference's own value for the same condition: a kill where the hunter was briefly conspicuous but is not conspicuous now. With `SCORE-PATIENT` it sums to **300**, which is what the reference pays for an approach that was never conspicuous at all — the two bonuses together are its top stealth rung, split across an instantaneous half and a sustained one. |
| `TUN-SCORE-PATIENT` | `SCORE-PATIENT` | +100 | pts | 75–150 | Never exceeded `TUN-SCORE-PATIENT-SPEED` in the 10 s before initiation. **Re-priced 2026-08-26 from +150 (ADR-0013).** It is now the *smaller* half of the stealth ladder, and invariant 18 is amended to say so: the reference pays 200 for being unseen at the moment of the kill and 300 for having been unseen throughout, so the sustained half is worth **100 on top**, not more than the instantaneous half. What the pair sums to is the number that matters. |
| `TUN-SCORE-PATIENT-WINDOW` | — | 10.0 | s | 8–15 | The lookback window for `SCORE-PATIENT`. Long enough that it cannot be gamed by decelerating at the last moment. |
| `TUN-SCORE-PATIENT-SPEED` | — | 3.4 | m/s | 2.6–4.4 | The speed `SCORE-PATIENT` requires you never to have exceeded. **This was `TUN-SPEED-JOG` until the ladder lost that rung, and the number is deliberately unchanged** — patience means exactly what it meant before, but it is a scoring threshold now rather than a speed anything travels at. It sits above `TUN-SPEED-STROLL` and below `TUN-SPEED-RUN` (invariant §17.23), which is what makes it a real line: a patient player may drift above their cruising speed while accelerating or being shoved by a crowd, and may not run. |
| `TUN-SCORE-HALFSEEN` | `SCORE-HALFSEEN` | +50 | pts | 25–100 | Suspicion in **Noticed** (30–69) at initiation — seen, but not conspicuously. **Added 2026-08-27 by the fidelity re-audit, which found our stealth ladder was a cliff where the reference's is a staircase.** With `SCORE-SILENT` at 200 and `SCORE-RECKLESS` at 0, a kill taken at Noticed — the commonest careless kill there is — paid the base 100 and nothing more, so being *slightly* seen cost exactly as much as being caught in the open. The reference pays its lowest rung for this, and this is that rung. **The value is the weakest-sourced number in this table**: the reference's own is *inferred* at 50 from a sequel raising that bonus to 150 and giving its old 50 to the rung below — treat the 50 as a shape rather than a measurement. It is also exactly half the unit of account, which is the only other thing pointing at it. **Invariant 32** keeps the ladder monotone and strictly positive here, so the cliff cannot come back by a retune. |
| `TUN-SCORE-MASKED` | `SCORE-MASKED` | +150 | pts | 100–200 | `ABIL-SECONDFACE` active at initiation. Equal to Patient: disguise is a *different* route to the same virtue. |
| `TUN-SCORE-FOCUS` | `SCORE-FOCUS` | +150 | pts | 100–200 | **Re-priced 2026-08-26 from +100 (ADR-0013)** to the reference's exact value. | Unbroken line of sight on the contract for the last `TUN-SCORE-FOCUS-WINDOW`. Pays for the hardest thing in the game: standing still and watching one person in a moving crowd. |
| `TUN-SCORE-FOCUS-WINDOW` | — | 3.0 | s | 2–10 | The required unbroken-LOS duration. **6.0 → 3.0 on 2026-12-29 (ADR-0032):** the reference asks for three seconds. |
| `TUN-SCORE-FOCUS-BREAK-GRACE` | — | 0.4 | s | 0.2–0.8 | LOS may lapse this long (an NPC passing between you) without resetting the window. Without it the bonus is unearnable in a crowd — which is exactly where it should be earned. |
| `TUN-SCORE-FROMABOVE` | `SCORE-FROMABOVE` | +100 | pts | 75–150 | Initiated from ≥ `TUN-SCORE-FROMABOVE-HEIGHT` above the target. Pays for the roof route, which otherwise only costs. |
| `TUN-SCORE-FROMABOVE-HEIGHT` | — | 3.0 | m | 2.5–4.5 | Roughly one storey. Above balcony rail height, below full roof height, so both strata qualify. |
| `TUN-SCORE-BLENDED` | `SCORE-BLENDED` | +200 | pts | 150–250 | Inside a blend action within `TUN-BLEND-SCORE-GRACE` of initiation. **The largest bonus in the game**, because it is the purest expression of the thesis: you waited, hidden, in plain sight, and let them come to you. |
| `TUN-SCORE-POISONED` | `SCORE-POISONED` | +75 | pts | 50–125 | Delayed-kill ability. **Dormant in MVP** — no MVP ability triggers it. Reserved for post-MVP `ABIL-NIGHTSHADE`. (ASM-0016) |
| `TUN-SCORE-LONGHUNT-1` | `SCORE-LONGHUNT` | +50 | pts | 25–100 | Chase > `TUN-SCORE-LONGHUNT-T1` before the kill. |
| `TUN-SCORE-LONGHUNT-2` | `SCORE-LONGHUNT` | +150 | pts | 100–200 | Chase > `TUN-SCORE-LONGHUNT-T2`. Replaces, does not stack with, tier 1. |
| `TUN-SCORE-LONGHUNT-T1` | — | 20.0 | s | 15–30 | Tier-1 threshold, measured from contract assignment or from first Compass lock, whichever is later. |
| `TUN-SCORE-LONGHUNT-T2` | — | 45.0 | s | 35–70 | Tier-2 threshold. Pays for the patient stalk that the whole game is about, and specifically counteracts the incentive to rush a kill before someone else's contract graph shifts. |
| `TUN-SCORE-VENDETTA` | `SCORE-VENDETTA` | +50 | pts | 25–150 | **100 → 50 on 2026-12-29 (ADR-0032), the reference's value.** Killing the player who last killed you. Only the most recent killer counts, and only until you die again. Emotional payoff, cheap to implement, generates stories. |
| `TUN-SCORE-VARIETY` | `SCORE-VARIETY` | +50 × n | pts | 25–75 | **The Godot build only: the Unreal build pays the three steps below instead (ADR-0032).** `n` = bonus types earned on this kill for the **first time in the current life**. Excludes itself, `SCORE-CONTRACT` and `SCORE-RECKLESS`. Resets on death. Pays for varying your approach across a streak. (ASM-0017) |
| `TUN-SCORE-FIRSTBLOOD` | `SCORE-FIRSTBLOOD` | +50 | pts | 25–100 | The match's first kill of a contract. The reference's value. **This row and the thirteen under it are new since 2026-12-29 (ADR-0032) and are the Unreal build's.** |
| `TUN-SCORE-ACROBATIC` | `SCORE-ACROBATIC` | +100 | pts | 50–150 | The kill began on a wall or in the air. The reference's value; it pays for the route nobody on the street is watching. |
| `TUN-SCORE-GROUNDED` | `SCORE-GROUNDED` | +50 | pts | 25–100 | The target could not stand up to it: stunned, staggered or choking. The reference's value. |
| `TUN-SCORE-POACHER` | `SCORE-POACHER` | +50 | pts | 25–100 | Another hunter of the same target stood within `TUN-SCORE-NEAR-RADIUS`: the kill was taken from them. The reference's value. |
| `TUN-SCORE-SAVIOR` | `SCORE-SAVIOR` | +50 | pts | 25–100 | The target was within `TUN-SCORE-NEAR-RADIUS` of its own target, who now lives. The reference's value. |
| `TUN-SCORE-NEAR-RADIUS` | — | 10.0 | m | 6–15 | What counts as near for Poacher and Savior. The reference's distance. |
| `TUN-SCORE-CHAIN` | `SCORE-CHAIN` | +50 | pts | 25–100 | A kill within `TUN-SCORE-CHAIN-WINDOW` of shaking off a hunter: from prey to hunter in one move. The reference's value. |
| `TUN-SCORE-CHAIN-WINDOW` | — | 10.0 | s | 6–15 | How long an escape is still warm. |
| `TUN-SCORE-LURE` | `SCORE-LURE` | +100 | pts | 50–100 | Your hunter killed a civilian who wears your face while you stood within `TUN-SCORE-NEAR-RADIUS` of it. The reference pays 50 to 100 for it; ours is the top of that, because hiding among one's own likes is what the crowd is for (law 4). |
| `TUN-SCORE-SHAKEN` | `SCORE-SHAKEN` | +50 × (n − 1) | pts | 25–100 | The escape got away from `n` hunters at once: 50 for two, 100 for three, as the reference pays. |
| `TUN-SCORE-VARIETY-FIVE` | `SCORE-VARIETY` | +200 | pts | 100–300 | Five different bonuses earned in this match. Counted over the whole match and not over a life, because the reference counts so: dying does not take back what a player has shown they can do. |
| `TUN-SCORE-VARIETY-TEN` | `SCORE-VARIETY` | +400 | pts | 200–600 | Ten different ones, on top of the first step. |
| `TUN-SCORE-VARIETY-FIFTEEN` | `SCORE-VARIETY` | +600 | pts | 300–900 | Fifteen, on top of both. Eighteen can be earned today. |
| `TUN-SCORE-RECKLESS` | `SCORE-RECKLESS` | 0 | pts | −100–0 | Suspicion ≥ `TUN-SUSPICION-TIER-EXPOSED` at initiation. **Neutralised 2026-08-26 from −50 (ADR-0013): the reference has no penalty of any kind.** Its enforcement is that a careless kill *earns less*, never that it costs. An Exposed kill already forfeits `SCORE-SILENT` and `SCORE-PATIENT` — 300 points — so a further −50 was punishment the reference does not levy. **The event still fires and is still shown**, at zero: the score feed telling you *you were seen* is the feedback, and deleting the event would delete the lesson with the penalty. The ID is retained rather than reused (§19). |
| `TUN-SCORE-STUN` | `SCORE-STUN` | **200** | pts | 75–250 | Equals `TUN-STUN-SCORE`. **100 → 200 on 2026-09-03 (ADR-0018)**: the reference pays **200** for a stun against **100** for a base assassination, so the old value under-paid the prey by half while claiming to be design law 5 written as a number. It still loses to a well-made kill (100 + up to 400 of stealth bonuses), which is the reference's ordering and the one law 5 now states. Invariant 19 is a **floor**, not a ratio. |
| `TUN-SCORE-ESCAPE` | `SCORE-ESCAPE` | +100 | pts | 75–150 | **Added 2026-08-29 (US-0097, ADR-0014).** Your pursuer's chase timer emptied while you were the prey. The reference's own value, and it lands **equal to a base kill**: surviving a hunt is worth what ending one is. **This row used to add "and to `TUN-SCORE-STUN`" and that stopped being true on 2026-09-03**, when ADR-0018 took the stun to 200 — the row directly above this one. The value is unchanged and is not in question; ADR-0014 sourced it and got it exactly. What changed is that the prey's three teeth are **not** priced alike: a read stun is the expensive one. Invariant 37. |
| `TUN-SCORE-CLOSECALL` | `SCORE-CLOSECALL` | +50 | pts | 25–100 | **Added 2026-08-29 (US-0097, ADR-0014).** …and the hunter was still within `TUN-PURSUIT-CLOSECALL-RADIUS` 10.0 m when it emptied. The reference's own value. **Half an escape**, because escaping from under the hunter's nose is the same achievement performed under pressure rather than a different achievement. |
| `TUN-SCORE-STUN-INVALID` | — | 0 | pts | — | Stunning a non-pursuer. Zero, plus `TUN-STUN-INVALID-STAGGER` and `TUN-STUN-INVALID-SUSPICION`. |
| `TUN-SCORE-DEATH-PENALTY` | — | 0 | pts | — | **Dying costs no points.** Only time. A points penalty for dying would make a losing player's position unrecoverable and would push them toward the safest, most boring play — which is the opposite of what a trailing player should do. |

### 11.1 Reference kill values

| Kill archetype | Bonuses | Total |
|---|---|---|
| Sprinting tackle-kill while Exposed | 100 | **100** |
| Careless but not Exposed | 100 | **100** |
| Clean walk-up kill | 100 + Silent 200 + Patient 100 | **400** |
| Watched, waited, struck | 100 + Silent 200 + Patient 100 + Focus 150 | **550** |
| The full patient blend kill | 100 + Silent 200 + Patient 100 + Focus 150 + Blended 200 | **750** |
| …plus Variety (5 new types) | + 250 | **1000** |
| …in the Final Contract phase (2×) | | **2000** |

Re-derived 2026-08-26 (ADR-0013). **750 is also the reference's own published worked example**
for a perfect kill, reached by a different split of the same total.

Ratio of the best patient kill to the sprint tackle: **7.5:1** (750 : 100), down from 13:1.
The brief requires 3–5×, so the best-case spread is now much closer to it — and the direction
is worth stating plainly: **converging on the reference made this game less punishing of
aggression, not more**, because the old 13:1 rested on a penalty the reference does not levy.

The ratio that actually governs play is the **expected** one, once bonus-fire probabilities,
failure rates and time costs are modelled. That works out at **2.55 : 1** per kill and
**2.36 : 1** over a full match — derived in [`BALANCE_MODEL.md`](BALANCE_MODEL.md) §3 and
summarised in [`../10_gdd/07_balance.md`](../10_gdd/07_balance.md) §4. Note this is *stronger*
than it sounds: carried through to win probability it puts a patient player ahead of an
equally-skilled aggressive one in ~90 % of matches. That is deliberately **not** tuned down
before telemetry exists, and a target is set after the first playtest with several humans; the reasoning and
the ordered lever list are in [`../10_gdd/07_balance.md`](../10_gdd/07_balance.md) §4.6–§4.8.

---

## 12. Camera — `SYS-CAMERA`

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-CAM-FOV-BLEND` | 55.0 | deg | 50–60 | Narrow FOV at blend-walk. Compresses the scene and makes faces readable at 20 m — you are *looking at people*. |
| `TUN-CAM-FOV-STROLL` | 60.0 | deg | 55–65 | " |
| `TUN-CAM-FOV-RUN` | 69.0 | deg | 64–74 | " |
| `TUN-CAM-FOV-CLIMB` | 62.0 | deg | 55–70 | The lens while climbing. Promoted from prose — GDD-02 §2.1's state table has framed a climb at 62° since it was written, without an ID, and `ClimbState` borrowed the deprecated Jog rung's 65° instead. Between stroll and run, because a climb is faster than a stroll and is not a commitment to speed. |
| `TUN-CAM-FOV-SPRINT` | 72.0 | deg | 68–80 | Wide FOV at sprint. Speed lines and peripheral distortion. The camera itself tells you that you are doing something conspicuous. |
| `TUN-CAM-FOV-BLEND-RATE` | 90.0 | deg/s | 60–140 | FOV transition speed between states. Fast enough to track a speed change, slow enough not to snap. |
| `TUN-CAM-FOV-MOTION-REDUCED` | 62.0 | deg | 55–70 | The single FOV motion-reduction mode locks to, replacing the whole ladder. Sits between stroll and run so no speed is framed unusually — the mode removes a warning channel and must not add a framing bias on top. Promoted from prose — [`../10_gdd/02_player_controller.md`](../10_gdd/02_player_controller.md) §9.4 gives the value without an ID. The compensating speed indicator it trades for is `SYS-UI`'s, in US-0084. |
| `TUN-CAM-ARM-LENGTH` | 2.6 | m | 2.2–3.2 | Spring-arm length. Far enough to see your own silhouette (you must be able to judge how you look), close enough to keep the crowd legible. |
| `TUN-CAM-ARM-HEIGHT` | 1.55 | m | 1.4–1.8 | Pivot height — roughly shoulder height on the tallest persona. |
| `TUN-CAM-REST-PITCH` | −13.0 | deg | −25–0 | The camera's resting downward tilt: where the arm sits with the look untouched, and where a stun snaps it. **Added 2026-09-29 (US-0105), measured against the reference**: level, the pawn's feet fell below the frame and its body hid the street ahead — GDD-02 §4.1's *accepted cost*, which the reference does not pay. At −13° the feet sit at about 97 % of the frame's height and the horizon at about 33 %, the reference's framing, with `TUN-CAM-ARM-LENGTH` and `TUN-CAM-ARM-HEIGHT` unchanged. Presentation only: `look_pitch` reaches the server and nothing there reads it. The Compass is a fixed ring round the legs at this framing (UI_UX_SPEC §1.1), so moving this moves what it circles; `test_the_compass_rings_the_legs.gd` says so. |
| `TUN-CAM-OCCLUSION-MARGIN` | 0.2 | m | 0.1–0.5 | How far short of an occluder the arm stops. Below it the near plane clips into geometry and the player sees through the wall; above it the camera reads as detached from the surface it is avoiding. Promoted from prose — GDD-02 §4.4 describes the pull-in without saying where it stops. |
| `TUN-CAM-OCCLUSION-PULL-RATE` | 12.0 | m/s | 8–20 | Speed at which the arm pulls in on collision. Fast, because a camera stuck in a wall in a game about looking at people is a critical failure. |
| `TUN-CAM-OCCLUSION-RESTORE-RATE` | 4.0 | m/s | 2–8 | Speed of restoration. Slower than pull-in, to avoid oscillation in doorways. |
| `TUN-CAM-CROWDSCAN-SPEED` | 0.45 | × | 0.3–0.7 | Look-sensitivity multiplier while holding the crowd-scan input. Slow, precise panning for reading a crowd — the game's central act, given its own input. |
| `TUN-CAM-CROWDSCAN-FOV` | 48.0 | deg | 42–54 | FOV while crowd-scanning. Narrower than any speed state: leaning in. |

---

## 13. Networking — `SYS-NET-*`

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-NET-SERVER-TICK` | 30 | Hz | 30–30 | Server simulation and authority rate. Fixed: every gameplay system is written against it. (ASM-0020) |
| `TUN-NET-CLIENT-INPUT-RATE` | 60 | Hz | 60–60 | Client input sample and send rate. Two input commands per server tick, so a 16 ms input is never lost to tick aliasing. |
| `TUN-NET-SNAPSHOT-RATE` | 30 | Hz | 15–30 | Snapshot send rate to each client. Equals the tick rate in MVP; the hook to halve it under bandwidth pressure exists and is untested. |
| `TUN-NET-INTERP-BUFFER` | 100 | ms | 80–150 | Snapshot interpolation delay for remote entities. Three server ticks. Fixed, not adaptive, in MVP. (ASM-0021) |
| `TUN-NET-LAGCOMP-MIN` | 100 | ms | — | Minimum rewind for kill/stun validation. |
| `TUN-NET-LAGCOMP-MAX` | 200 | ms | 150–250 | Maximum rewind. The ceiling is the important half: it caps how far into the past a high-ping player may reach, putting the cost of bad connections on the player who has one. (ASM-0022) |
| `TUN-NET-LAGCOMP-HISTORY` | 500 | ms | 300–1000 | Length of the server's positional history ring buffer. 2.5× the max rewind, so the buffer is never the binding constraint. |
| `TUN-NET-RECONCILE-THRESHOLD` | 0.10 | m | 0.05–0.25 | Positional error above which the client replays its input buffer against the server state. Below it, error is smoothed silently. Set at 10 cm: smaller than a step, larger than float noise. |
| `TUN-NET-RECONCILE-SMOOTH-TIME` | 0.12 | s | 0.08–0.25 | Time over which a small correction is visually blended, so reconciliation never produces a visible snap. |
| `TUN-NET-INPUT-BUFFER-SIZE` | 32 | count | 16–64 | Client-side unacknowledged input history. ~0.5 s at 60 Hz. |
| `TUN-NET-BANDWIDTH-BUDGET-DOWN` | 96 | kbit/s | 64–160 | Per-client downstream budget at 6 players + 90 NPCs. Budget breakdown in [`../20_tdd/04_networking.md`](../20_tdd/04_networking.md) §7. |
| `TUN-NET-BANDWIDTH-BUDGET-UP` | 16 | kbit/s | 8–32 | Per-client upstream. Input commands only. |
| `TUN-NET-TIMEOUT` | 10.0 | s | 5–20 | Peer timeout before the server treats a client as disconnected and repairs the contract cycle. |
| `TUN-NET-QUANT-POS` | 0.01 | m | — | Position quantisation step for replication (1 cm). |
| `TUN-NET-QUANT-YAW` | 1.0 | deg | — | Yaw quantisation step (8 bits over 360°). |
| `TUN-NET-NPC-CULL-RADIUS` | 70.0 | m | 50–90 | NPCs beyond this radius from a client are not replicated to that client. Slightly beyond `TUN-COMPASS-RANGE-MAX` so a culled NPC can never affect anything the client can perceive. |
| `TUN-NET-NPC-RATE-LOD-RADIUS` | 45.0 | m | 25–70 | **Beyond this, an NPC is replicated at `TUN-NET-NPC-RATE-LOD-HZ` instead of `TUN-NET-SNAPSHOT-RATE`.** [TDD-04](../20_tdd/04_networking.md) §7.2 has specified 45 m since M0 and no tunable carried it, because rate LOD had nothing to apply to until the crowd went on the wire in US-0030 — the same omission `TUN-CROWD-IDLE-DURATION-MIN/-MAX` and `TUN-CROWD-CLONE-LOCAL-RADIUS` had, and the value is the document's own. **It is deliberately NOT `TUN-PERF-CROWD-LOD-MID`**, which carries the same 45 m today: that one bands how often a *brain* is stepped, which is a CPU question, and this one decides how often a record is *sent*. They are free to diverge and the day they do, conflating them would silently apply a CPU decision to the wire. Must not exceed `TUN-NET-NPC-CULL-RADIUS` (invariant §17.30). |
| `TUN-NET-NPC-RATE-LOD-HZ` | 10.0 | Hz | 5–30 | **The reduced send rate for NPCs beyond `TUN-NET-NPC-RATE-LOD-RADIUS`.** [TDD-04](../20_tdd/04_networking.md) §7.2's own figure. It is **NPC-only by design**: §7.2 justifies the tier with *"those NPCs are outside all gameplay radii anyway"*, which is not true of a **player** at 46 m — one interpolated at 10 Hz would be visibly coarse, and applying this to remote pawns would be a design error rather than an optimisation. Interpolation error for a strolling NPC across 100 ms is under 15 cm, far below every gameplay radius. Must not exceed `TUN-NET-SNAPSHOT-RATE` (invariant §17.31). |

---

## 14. Performance budgets — see [`../30_bible/PERFORMANCE_BUDGET.md`](../30_bible/PERFORMANCE_BUDGET.md)

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-PERF-FRAME-BUDGET` | 16.6 | ms | — | 60 fps at 1080p on the reference machine. Non-negotiable target. |
| `TUN-PERF-CROWD-BUDGET` | 2.0 | ms | — | Total CPU for 90 NPCs: AI, navigation, animation LOD. Caps `TUN-CROWD-COUNT-MAX`. |
| `TUN-PERF-NET-BUDGET` | 1.5 | ms | — | Client-side serialisation, interpolation and reconciliation. |
| `TUN-PERF-GAMEPLAY-BUDGET` | 2.0 | ms | — | Suspicion, detection, abilities, scoring on the client mirror. |
| `TUN-PERF-UI-BUDGET` | 1.0 | ms | — | HUD, Compass, score feed. |
| `TUN-PERF-RENDER-BUDGET` | 9.0 | ms | — | Everything the renderer does. |
| `TUN-PERF-SERVER-TICK-BUDGET` | 8.0 | ms | — | Headless server, per 33 ms tick. Leaves 25 ms of headroom — a server that is merely *usually* on time produces intermittent, unreproducible feel bugs. |
| `TUN-PERF-CROWD-LOD-NEAR` | 20.0 | m | 15–30 | Full animation and 30 Hz AI update inside this radius. |
| `TUN-PERF-CROWD-LOD-MID` | 45.0 | m | 30–60 | Reduced animation, 10 Hz AI update. |
| `TUN-PERF-CROWD-LOD-FAR` | 70.0 | m | — | Beyond: 2 Hz AI, no animation, impostor rendering. Equals `TUN-NET-NPC-CULL-RADIUS`. |
| `TUN-PERF-CROWD-REPATH-PER-TICK` | 3 | count | 1–10 | How many NPCs may ask the navigation server for a **new path** in one tick. TDD-08 §12 Q2's own answer to whether `NavigationAgent3D` amortises at 90 agents: a path query is the crowd's only unbounded per-agent cost, and ninety arriving in one tick is a server *hitch* rather than a slow tick. At the 30 Hz net tick this still serves the whole crowd inside a second, well within the 2 s the director takes to rebalance anything. |

**Note on LOD and fairness:** animation LOD must never change an NPC's *silhouette or gait*
inside `TUN-COMPASS-RANGE-MAX`, because that is a distance at which a player is trying to
distinguish clones from players. LOD may reduce fidelity; it may not change what the crowd
*says*. This constraint is why `TUN-PERF-CROWD-LOD-MID` is set at 45 m rather than lower.

---

## 15. UI and audio timing

| ID | Value | Unit | Range | Rationale |
|---|---|---|---|---|
| `TUN-UI-READABILITY-TARGET` | 0.5 | s | — | Every HUD state must be parseable in this long. The test procedure is in [`../30_bible/UI_UX_SPEC.md`](../30_bible/UI_UX_SPEC.md) §9. |
| `TUN-UI-SCOREFEED-DURATION` | 4.0 | s | 3–6 | How long a score-feed line persists. Long enough to read three stacked bonuses. |
| `TUN-UI-SCOREFEED-MAX-LINES` | 4 | count | 3–6 | Simultaneous lines before the oldest is dropped. |
| `TUN-UI-SCOREFEED-STAGGER` | 0.12 | s | 0.08–0.25 | Delay between stacked bonuses appearing on one kill. They arrive as a *sequence*, which is far more readable — and more satisfying — than a block. |
| `TUN-UI-NOTICE-DURATION` | 3.0 | s | 2–5 | How long a one-line notice — *a new pursuer is on you*, *you have taken the lead* — stays up (US-0105). Long enough to read six words without looking straight at them; the reference's own notice is gone within a few seconds, and no source gives the figure, so it is **ours**. A second notice waits for the first rather than replacing it. |
| `TUN-UI-TIER-TRANSITION-TIME` | 0.25 | s | 0.15–0.4 | Visual transition when your own suspicion tier changes. |
| `TUN-UI-DAMAGE-VIGNETTE-TIME` | 0.8 | s | — | Duration of the exposed-tier screen-edge vignette fade. |
| `TUN-AUDIO-COMPASS-DUCK` | −6.0 | dB | −3–−12 | Ducking applied to ambience when the Compass pulse plays. The pulse must never be masked by crowd noise: it is the primary information channel. |
| `TUN-AUDIO-STING-DUCK` | −12.0 | dB | −8–−18 | Ducking on the prey warning sting. Aggressive, because this is the single most important sound in the game. |
| `TUN-AUDIO-OCCLUSION-LOWPASS` | 900 | Hz | 600–1600 | Low-pass cutoff for sound sources occluded by geometry. |
| `TUN-AUDIO-FOOTSTEP-RADIUS-BLEND` | 4.0 | m | 3–6 | Audible radius of a blend-walking player's footsteps. |
| `TUN-AUDIO-FOOTSTEP-RADIUS-SPRINT` | 18.0 | m | 12–26 | Audible radius at sprint. 4.5× — running is *loud*, and the audio channel is a genuine, unblockable information leak. |

---

## 16. Player-count scaling

Values that change with lobby size. Everything not listed here is constant.

| Tunable | 4 players | 5 players | 6 players (centre) | Rationale |
|---|---|---|---|---|
| `TUN-CROWD-COUNT-DEFAULT-4P` / `-5P` / `-6P` | 66 | 72 | 78 | Fewer players need fewer clones for equal per-player anonymity. *Corrected 2026-08-04: this row previously cited `TUN-CROWD-COUNT`, which has no definition row anywhere — see §9.* |
| Clones per persona | 10 | 11 | 12 | Derived: `(count − filler) / 4`. |
| Filler count | 26 | 28 | 30 | Roughly constant — the city's texture does not depend on lobby size. |
| Playable area | Inner 90 × 90 m | Full | Full | At 4 players the outer ring is soft-bounded (see [`../10_gdd/05_level_design.md`](../10_gdd/05_level_design.md) §6), so encounters stay frequent. |
| `TUN-COMPASS-RANGE-MAX` | 50 m | 55 m | 60 m | Scaled with the playable area so signal density is constant. |
| `TUN-MATCH-DURATION` | 480 s | 480 s | 480 s | Unchanged. Match length is a scheduling property, not a balance one. |
| Expected kills/player/match | ~4.0 | ~4.3 | ~4.6 | Modelled in [`BALANCE_MODEL.md`](BALANCE_MODEL.md) §3. |

---

## 17. Validation rules (asserted by `test_tuning_ranges.gd`)

Beyond each row's own Range, these cross-field invariants are asserted at load:

| # | Invariant | Why |
|---|---|---|
| 1 | `TUN-SPEED-BLENDWALK == TUN-CROWD-NPC-SPEED-STROLL` | A player at blend-walk must be indistinguishable from an NPC by motion. The single most important invariant in the file. |
| 2 | `TUN-SPEED-BLENDWALK < STROLL < RUN < SPRINT` | The ladder must be monotonic. Four rungs since the Jog rung was deprecated. |
| 3 | `TUN-SUSPICION-DECAY-SPEED-CEILING == TUN-SPEED-STROLL` | The decay cliff sits exactly at the top civilian speed. |
| 4 | `TUN-SUSPICION-TIER-NOTICED < TUN-SUSPICION-TIER-EXPOSED` | — |
| 5 | `TUN-SUSPICION-HYSTERESIS < TUN-SUSPICION-TIER-NOTICED` | Hysteresis cannot exceed the first tier or a player can never leave it. |
| 6 | `TUN-STUN-RANGE > TUN-KILL-RANGE` | The prey's reach must exceed the hunter's. Non-negotiable. |
| 7 | `TUN-STUN-MIN-TIER <= TUN-COMPASS-WARN-MIN-TIER` | A pursuer the prey was warned about is always stunnable; the floor may sit below the warning and never above it. **Was `== TUN-SUSPICION-TIER-NOTICED` until 2026-10-01**, when ADR-0022 A lowered the floor to 0. |
| 8 | `TUN-COMPASS-WARN-MIN-TIER == TUN-SUSPICION-TIER-NOTICED` | The prey warning fires at Noticed. Until 2026-10-01 it was also the stun gate's threshold, so *"I was warned about them"* and *"I can stun them"* were one condition; since ADR-0022 A every pursuer can be stunned, and invariant 7 keeps the warning a subset of what is stunnable. |
| 9 | `TUN-COMPASS-PULSE-MIN < TUN-COMPASS-PULSE-MAX` | — |
| 10 | `TUN-COMPASS-LOCK-RANGE < TUN-COMPASS-RANGE-MAX` | — |
| 11 | `TUN-WHISPERBOLT-RANGE-MIN > TUN-KILL-RANGE` | Whisperbolt may never substitute for melee. |
| 12 | `TUN-CINDERFALL-RADIUS >= 2 × TUN-KILL-RANGE` | The cloud must reach somebody standing at kill range from its caster. *Until ADR-0023 the reason was that it must deny a kill attempt; it no longer denies one.* |
| 13 | `TUN-CROWD-GAWK-DURATION < TUN-CORPSE-LIFETIME` | Two distinct information phases. |
| 14 | `TUN-CROWD-NPC-SPEED-FLEE < TUN-SPEED-SPRINT` | A sprinting player cannot hide inside a startle wave. |
| 15 | `TUN-KILL-ANIM-DURATION <= TUN-FEEL-MAX-COMMIT` | — |
| 16 | `TUN-NET-LAGCOMP-MAX <= TUN-NET-LAGCOMP-HISTORY / 2` | The history buffer is never the binding constraint. |
| 17 | `TUN-NET-NPC-CULL-RADIUS >= TUN-COMPASS-RANGE-MAX` | A culled NPC can never affect anything the client can perceive. |
| 18 | `TUN-SCORE-SILENT + TUN-SCORE-PATIENT >= 3 × TUN-SCORE-CONTRACT` | **Amended 2026-08-26 (ADR-0013).** It used to read `BLENDED > PATIENT > SILENT`, which encoded a hierarchy the reference does not have. What the thesis actually needs is that the stealth ladder's top rung pays **at least three base kills** — that is the reference's ratio, and it is the whole of how a game with no penalty for recklessness still makes patience correct. The split between the two halves is ours; the sum is not. |
| 19 | `TUN-SCORE-STUN > TUN-SCORE-CONTRACT` | **Amended 2026-09-03 (ADR-0018)** from `==`. Defence outscores the cheapest offence — the reference's 200 against 100. A floor rather than a ratio: a stun must still lose to a well-made kill. |
| 20 | `sum(TUN-PERF-*-BUDGET for client) <= TUN-PERF-FRAME-BUDGET` | The budget must actually add up. Currently 15.5 / 16.6 ms, leaving 1.1 ms of margin. |
| 21 | `TUN-CAM-FOV-BLEND < STROLL < RUN < SPRINT` | The FOV ladder is a warning channel ([`../10_gdd/02_player_controller.md`](../10_gdd/02_player_controller.md) §4.2), and it only warns while it runs the same direction as the speed ladder it mirrors. Inverted, speed would read as calm and slowing down would read as alarm — the thesis, backwards, in the one channel that reaches the player pre-consciously. |
| 24 | `TUN-TRAVERSE-GAP-PROBE-DEPTH >= TUN-TRAVERSE-CLIMB-MAX-HEIGHT` | **Anything you can climb up, you can fall down.** A probe shallower than the tallest single climb cannot measure the drop back down it, and an unmeasured drop is one the planner must refuse rather than guess at. This is the invariant that would have caught a 5 m probe under an 8.5 m façade. |
| 26 | `TUN-TRAVERSE-HOP-STANDING < TUN-TRAVERSE-HOP-COMMITTED` | The committed rung must be the taller one, or speed buys a *smaller* jump and the ladder reads backwards in the one place a player can see it directly. |
| 27 | `TUN-CROWD-IDLE-DURATION-MIN < TUN-CROWD-IDLE-DURATION-MAX` | The brain draws an idle pause between the two. Inverted, `randf_range` returns values outside the intended band and every NPC's pause becomes wrong in the same direction — a crowd that all moves off together, which reads as a mechanism rather than a city. |
| 28 | `2 × TUN-CROWD-ANCHOR-ARRIVE-RADIUS <= TUN-BLEND-POCKET-RADIUS` | **An idle anchor must form a valid blend pocket.** The arrival radius is the reason a hiding player has somebody to stand beside: NPCs that stop anywhere within it are at most twice it apart, and that spread has to fit inside the radius `TUN-BLEND-POCKET-MIN-NPC` is counted in. Widen the arrival radius past this and anchors quietly stop producing pockets — nothing errors, and the game simply has fewer places to hide. |
| 30 | `TUN-NET-NPC-RATE-LOD-RADIUS <= TUN-NET-NPC-CULL-RADIUS` | **An NPC that is not replicated cannot have a send rate.** Past the cull radius nothing is sent at all, so a rate-LOD radius beyond it would describe a band that does not exist — and the symptom would be nothing whatsoever, because the code would simply never reach that branch. The reverse order is the meaningful one: full rate near, reduced rate in the band between, silence beyond. |
| 31 | `TUN-NET-NPC-RATE-LOD-HZ <= TUN-NET-SNAPSHOT-RATE` | **A "reduced" rate above the snapshot rate is not a reduction.** The stride is `snapshot_rate / rate_lod_hz` rounded to a whole number of ticks; inverted, it computes to zero or one and every far NPC is sent every tick while the tunable claims otherwise. The bandwidth budget would then be missed by a mechanism that reports itself as working. |
| 32 | `TUN-SCORE-SILENT > TUN-SCORE-HALFSEEN > TUN-SCORE-RECKLESS` **and** `TUN-SCORE-HALFSEEN > 0` | **The stealth ladder is a staircase, not a cliff.** Added 2026-08-27. Every rung must pay strictly less than the one above it and strictly more than nothing, which is the property the re-audit found missing: with no middle rung, a kill at Noticed and a kill at Exposed were worth the same, and the scoring stopped discriminating exactly where the interesting play is. The second clause is the one that matters — `> 0` rather than `>= 0` — because a zero here restores the cliff while every ordering assertion above it still passes. |
| 33 | `TUN-COMPASS-CONE-FULL-RADIUS == TUN-COMPASS-LOCK-RANGE` **and** `> TUN-KILL-RANGE + TUN-KILL-VALIDATION-GRACE` | **The arc must be a whole ring before it could name a body, and it hands over to the lock.** Added 2026-08-27 with the widening arc and **amended twice the same day**, as the ring radius was judged too tight at the controls at 4.0 m and again at 6.0. The first clause is where 20.0 m comes from: the Compass stops pointing at exactly the range where the lock starts working, so a player learns **one** boundary rather than two — outside it the instrument points, inside it you look. The second is the thesis: inside kill reach the instrument has stopped saying which way, so it can never point at the one body you are about to stab. **The second clause is implied by the first at the shipped ranges** (the least legal lock range is 15.0 m and the largest legal validated reach 3.8 m) and is kept anyway, because it is the clause that would fire if either band widened. |
| 29 | `TUN-CROWD-CLONE-LOCAL-RADIUS <= TUN-NET-NPC-CULL-RADIUS` | **A clone kept near a player must be a clone that player can see.** The director spends crowd on holding the local minimum; if the radius it holds ever reached past the radius NPCs are replicated in, it would be spending that crowd on figures no client ever receives — the anonymity guarantee would be enforced against an invisible population, and every test of it would still pass. |
| 25 | `TUN-TRAVERSE-DROP-MIN-HEIGHT <= TUN-TRAVERSE-VAULT-MAX-HEIGHT` | A lip you cannot vault up must not be dismissed as a step down. Keeps the two judgements from crossing. |
| 23 | `TUN-SPEED-STROLL < TUN-SCORE-PATIENT-SPEED < TUN-SPEED-RUN` | Patience has to be a line you can cross. Below stroll it would be unearnable — a player travelling at their cruising speed would already have lost it — and at or above run it would be unlosable without committing, which is the one thing it is meant to price. |
| 22 | `TUN-CAM-FOV-BLEND <= TUN-CAM-FOV-MOTION-REDUCED <= TUN-CAM-FOV-SPRINT` | Motion-reduction replaces the ladder with one value. Outside the ladder's own span that value would frame *every* speed unusually, which is a second cost on top of the warning channel the mode already gives up. |
| 34 | `TUN-PURSUIT-DURATION >= TUN-COMPASS-WARN-RADIUS / TUN-SPEED-BLENDWALK` | **Escaping must never require speed.** Added 2026-08-29 (US-0097). The chase has to last at least as long as the prey needs to walk out of warning range at civilian pace; shorter, and the only reliable escape is to run, which costs anonymity — design law 1 inverted by a tuning value, with nothing anywhere reporting it. The shipped value is that quotient exactly, so this invariant is an equality today and a floor tomorrow. |
| 35 | `TUN-PURSUIT-SIGHT-RANGE >= TUN-COMPASS-WARN-RADIUS` | **A chase must be sustainable at the range it opens at.** A chase begins when a careless hunter comes within `TUN-COMPASS-WARN-RADIUS`; if sight reached less far, the hunter would begin losing the contract while standing exactly where they triggered it, and the bar would drain during the one phase the hunter is doing everything right. |
| 36 | `TUN-PURSUIT-SIGHT-CONE >= TUN-COMPASS-LOCK-CONE` | **The pursuit test must be the wider of the two, or it cannot ride the lock's raycast.** `SYS-DETECTION` spends one line-of-sight query per watching hunter and both questions are asked of the same ordered pair; the wider cone runs first and the narrower is then a pure angle test on the same answer. Inverted, the pursuit would need a second cast per chase against a budget of 2-6 — and the cost would appear as a frame-time regression nobody could attribute. |
| 37 | `TUN-SCORE-ESCAPE == TUN-SCORE-CONTRACT` | **Surviving a hunt is worth what ending one is.** The same statement invariant 19 makes about `TUN-SCORE-STUN`, and for the same reason: the prey's two outcomes — stun the hunter, or lose them — must both price against the kill they prevented, or one of them becomes the only one worth playing for. |
| 38 | `TUN-CROWD-CIRCLE-RADIUS + TUN-CROWD-ANCHOR-ARRIVE-RADIUS <= TUN-BLEND-POCKET-RADIUS` and `TUN-CROWD-IDLE-GROUP-SIZE-MAX >= TUN-BLEND-POCKET-MIN-NPC` | **A full conversation circle is a blend pocket.** Added 2026-10-04 (US-0103). A player standing in its middle must have every member within the pocket radius, however far from its place each one stopped, and the largest circle must hold enough figures to count. |
| 39 | `TUN-TRAVERSE-LEAP-UP > TUN-TRAVERSE-HOLD-REACH-UP` **and** `TUN-TRAVERSE-LEAP-ASIDE > TUN-TRAVERSE-HOLD-REACH-ASIDE` | **A leap must reach further than an arm.** Added 2026-12-29 (ADR-0030). Inverted, a press on the wall takes the player less far than the stick does alone, and the button reads as broken. |

---

## 18. Open questions

| # | Question | Blocking? | Needed by |
|---|---|---|---|
| 1 | Is `TUN-SUSPICION-GAIN-WITNESSED-KILL` (§3.3) an addition beyond the brief? Yes — it was added to give theatre spaces mechanical weight. It can be set to 0 to disable without any other change. | No | M4 |
| 2 | `TUN-COMPASS-RANGE-MAX` scaling by player count (§16) assumes the map soft-bounds at 4 players. If the soft-bound is cut, this scaling must be cut too. | No | M5 |
| 3 | `TUN-SCORE-DEATH-PENALTY = 0` is a strong design position. If playtests show players suiciding to reroll a bad contract, a small penalty or a respawn-delay escalation is the first lever. | No | M6 |
| 4 | Whether `TUN-NET-SNAPSHOT-RATE` can be halved to 15 Hz for distant NPCs. Would buy ~30 % of the bandwidth budget. Untested. | No | M3 |

---

## 19. Deprecated tunables

Retired IDs are kept here forever and **never reused**
([`../30_bible/NAMING_AND_IDS.md`](../30_bible/NAMING_AND_IDS.md) §2.3). They are written as
prose rather than as table rows on purpose: the codegen parses every row of every table in this
file, so a deprecated row would go on generating a field.

The first six were retired together, when the speed ladder lost its Jog rung and `INPUT-RUN`
stopped meaning two different things. The two camera entries went with the shoulder offset.

### TUN-SUSPICION-GAIN-OPEN — NEUTRALISED 2026-09-15, not removed

Set to **0** by ADR-0020. It was 6.0/s whenever no NPC stood within
`TUN-SUSPICION-OPEN-RADIUS`, at any speed including standing still — and because no decay
runs while any source pays, a player walking alone reached **Noticed in 5 s and Exposed in
11.7 s** without running, climbing or doing anything a civilian would not.

**The reference charges nothing for being alone.** Its detection moves on high-profile
actions performed in the other player's sight, and walking is low profile wherever it
happens; groups and hiding places bear on the *escape* and on the `Hidden`/`Incognito`
bonuses, never on whether a walker is noticed. The empty plaza is still dangerous there —
*visually*, because a hunter scanning it has one thing to look at — which is the same
pressure GDD-03 §4 already describes for the concealment props.

**The ID, the field and the condition are retained.** `SuspicionSources.of` still reads the
radius and lists the `OPEN` bit only while this value is above zero, so the wire slot holds
and restoring the number restores the mechanic in one edit. The ID may never be reused.

### TUN-SCORE-RECKLESS — NEUTRALISED 2026-08-26, not removed

Set to **0** by ADR-0013. It was −50: the game's only points penalty, derived as half a kill
so that a caught-out player still had a reason to finish rather than abandon the approach.

**The reference has no penalty of any kind.** It enforces the thesis entirely by paying a
stealthy kill several times a careless one, and an Exposed kill here already forfeits
`SCORE-SILENT` and `SCORE-PATIENT` — 300 points — which is that enforcement. A further −50 was
punishment the reference does not levy, stacked on top of it.

**The ID is retained and the event still fires**, at zero. A score feed line reading
*Reckless* with no points attached still tells a player they were seen, which is the half of
the bonus that was doing the teaching. The number may be restored, but the ID may never be
reused for anything else.

### TUN-SPEED-JOG — DEPRECATED 2026-08-12, superseded by TUN-SCORE-PATIENT-SPEED

3.4 m/s. The Jog rung was removed from the ladder: `INPUT-RUN` now means Run, and the ladder is
blend-walk → stroll → run → sprint. **The number survives as `TUN-SCORE-PATIENT-SPEED`**, so
`SCORE-PATIENT` is unchanged in every respect except which ID names its threshold.

### TUN-SUSPICION-GAIN-JOG — DEPRECATED 2026-08-12, no successor

4.0/s. There is no Jog state to charge. The cheap-speed role it played is now filled by Stroll,
which is not cheap but *free*, and the cliff between free and 14/s is the ladder's whole shape.

### TUN-CAM-FOV-JOG — DEPRECATED 2026-08-12, no successor

65°. The FOV ladder mirrors the speed ladder (invariant §17.21) and has four rungs now: 55 → 60
→ 69 → 72.

### TUN-SPEED-RUN-HOLD — DEPRECATED 2026-08-12, superseded by TUN-SPEED-RUN-RESOLVE

0.35 s. It measured how long `INPUT-RUN` had to be held before Jog escalated to Run. With no Jog
to escalate from there is nothing for it to time.

### TUN-SPEED-SPRINT-HOLD — DEPRECATED 2026-08-12, no successor

0.4 s. **This one is a design change, not a rename.** Sprint had two routes: a double-tap, or a
sustained hold past 0.4 s. Holding `INPUT-RUN` now means Run and keeps meaning Run for as long as
it is held, so a sustained hold cannot also mean Sprint — the two readings are the same gesture.
Sprint is the double-tap, and on a pad the full trigger plus traverse (GDD-02 §1.3).

The friction §1.5 defends is not weakened by this: it moves entirely into the double-tap, which
is still an input you cannot enter by leaning on a key. What is lost is a second route to the
same place, and what is gained is a Run you can hold.

### TUN-CAM-SHOULDER-OFFSET — DEPRECATED 2026-08-12, no successor

0.45 m. **The camera has no lateral offset: the pawn is centred, and GDD-02 §4.1 now says so.**
Two reasons, in the order they were found. It never worked — `CameraRig` slid the camera sideways
and then aimed at the pivot, which is the pawn's own axis, so the pawn re-centred in view however
far the camera moved; the offset changed the viewing angle and never the composition. And a
centred model is the right shot for a game where the player is *reading their own silhouette*: an
over-the-shoulder offset exists to clear a firing line, and there is no firing line here.

It was invisible for three stories because the pawn was invisible (US-0091).

### TUN-CAM-SHOULDER-SWAP-TIME — DEPRECATED 2026-08-12, no successor

0.25 s. It timed a blend between two offsets that no longer exist. `INPUT-SHOULDER` is deprecated
with it — retained as an ID, bound to nothing.

### TUN-SPEED-SPRINT-DOUBLETAP — DEPRECATED 2026-08-12, superseded by TUN-SPEED-RUN-RESOLVE

0.25 s. Kept as a separate window it would fight the new one: Run would engage at 0.15 s and
Sprint would take it away at 0.20, which is exactly the "runs a little bit first" the resolve
window exists to remove. One window decides both.

