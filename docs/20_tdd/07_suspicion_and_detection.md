---
id: TDD-07-SUSPICION
title: "TDD Chapter 7 — Suspicion, Blend and Detection"
version: 0.1.0
status: draft
owner: Technical Director
last_updated: 2026-12-28
depends_on: [TDD-01-ARCHITECTURE, TDD-03-TICK, TDD-04-NET, GDD-03-SOCIAL-STEALTH, ADR-0002]
---

# TDD Chapter 7 — Suspicion, Blend and Detection

> **Context restated.** In Project Sottovoce every player has a hidden **suspicion** value in
> [0, 100] driving three tiers — **Anonymous** (< 30), **Noticed** (30–69), **Exposed** (≥ 70).
> Suspicion rises with speed, roof presence, climbing, bumping NPCs and loud abilities
> (being alone cost +6/s until [ADR-0020](../00_meta/adr/ADR-0020-walking-alone-costs-nothing.md),
> 2026-09-15, and costs nothing now); it decays at 8/s **only** at stroll speed or slower. Tier is not a broadcast: a
> player at 100 suspicion looks completely ordinary to everyone except their hunter and their
> prey. Blend actions crush suspicion to 0 over 1.2 s. Standing still among ≥ 4 NPCs must be
> the strongest defensive play in the game.
>
> **Implements:** `SYS-SUSPICION`, `SYS-BLEND`, `SYS-DETECTION`, and the server half of
> `SYS-COMPASS` (lock progression and reveal, §4.5 — the client half is
> [`11_ui_architecture.md`](11_ui_architecture.md) §2.2).

---

## 1. The per-tick pipeline

All three systems run **once per 30 Hz net tick**, in this order, positions 5 and 6 of
`MatchDirector`'s sequence ([`01_architecture.md`](01_architecture.md) §4).

```mermaid
flowchart TD
    IN["Input: final pawn positions (step 2-3)<br/>final NPC positions (step 4)"] --> B

    subgraph SUS["SYS-SUSPICION — one pass over 6 pawns"]
        B["1. Resolve blend state<br/>validate, crush, or break"] --> C
        C["2. Sum continuous gain sources<br/>speed + stratum + climb + open"] --> D
        D["3. Apply pending impulses<br/>bump, loud ability, failed kill, witness"] --> E
        E["4. Integrate: gain XOR decay<br/>never both (ASM-0008)"] --> F
        F["5. Clamp to 0..100"] --> G
        G["6. Evaluate tier WITH hysteresis"] --> H
        H["7. Emit tier-change events"]
    end

    H --> I

    subgraph DET["SYS-DETECTION — 6x6 observer matrix"]
        I["8. For each ordered pair (O,S):<br/>compute render_state(O,S)"] --> J
        J["9. Evaluate prey warnings<br/>pursuer within 15 m AND >= Noticed"] --> K
        K["10. Advance compass locks<br/>cone + range + LOS"]
    end

    K --> OUT["Output: per-observer render states,<br/>warnings, lock fractions -> SnapshotBuilder"]
```

### 1.1 The two ordering guarantees, and why each is load-bearing

| Guarantee | Consequence of violating it |
|---|---|
| **Crowd (step 4) resolves before suspicion (step 5)** | The nearest-NPC reading (its gain `TUN-SUSPICION-GAIN-OPEN` is 0 since ADR-0020; the reading is still taken every tick) and blend-pocket validity both depend on NPC positions. Computing suspicion against last tick's crowd would let a player accrue "alone" suspicion inside a pocket that has already re-formed — the player believes they are blended and is not. **This is the most damaging silent failure in the game** ([`../10_gdd/03_social_stealth.md`](../10_gdd/03_social_stealth.md) §13 failure mode 7) |
| **Suspicion (step 5) resolves before detection (step 6)** | Detection renders per-observer state *from tier*. One tick of lag means the silhouette tint disagrees with the tier indicator, which is an information-channel defect in a game made of information channels |

Both are asserted by `test_system_tick_order.gd`.

---

## 2. `SYS-SUSPICION`

### 2.1 The integrator

Pure Core function, unit-testable with no engine. This is the highest-value test target in the
project after the contract cycle.

```gdscript
## Pure. Advances one player's suspicion by one tick.
## Gain and decay are MUTUALLY EXCLUSIVE (ASM-0008): above stroll speed there
## is no concurrent decay, so the ladder's costs are the full costs, not
## net-of-decay ones. Without this, a cheap gain against -8/s decay would be
## NEGATIVE and the entire speed ladder would invert.
class_name SuspicionMath
extends RefCounted

static func integrate(s: SuspicionState, t: SuspicionTuning, dt: float) -> float:
    # Blend overrides everything: linear crush toward zero.
    if s.blending:
        var crush := (Tuning.suspicion.max_value / t.blend_crush_time) * dt
        return move_toward(s.value, 0.0, crush)

    var gain := 0.0
    match s.speed_state:
        SpeedState.RUN:    gain += t.gain_run        # 14.0
        SpeedState.SPRINT: gain += t.gain_sprint     # 25.0
        SpeedState.CLIMB:  gain += t.gain_climb      # 12.0
    if s.stratum == Stratum.ROOF:
        gain += t.gain_roof                          # 18.0 — for PRESENCE, not movement
    if t.gain_open > 0.0 and s.nearest_npc_distance > t.open_radius:  # 6.0 m
        gain += t.gain_open                          #  0.0 since ADR-0020; was 6.0

    var decay := 0.0
    if gain == 0.0 \
       and s.speed <= t.decay_speed_ceiling \
       and s.ticks_since_gain >= Tuning.ticks(&"TUN-SUSPICION-DECAY-DELAY"):
        decay = t.decay_base                         #  8.0
        if s.has_stillness and s.speed <= t.stillness_speed_ceiling:
            decay *= t.stillness_mult                # 1.40

    return clampf(s.value + (gain - decay) * dt, 0.0, t.max_value)
```

**`TUN-SUSPICION-DECAY-DELAY` (0.6 s, 18 ticks) closes MOST of the tap-sprint exploit.** Without
it, a player alternating sprint and stroll at 4 Hz gains 25/s half the time and loses 8/s the
other half, netting +8.5/s while travelling at ~4.2 m/s average. With it they pay the full sprint
rate for every sprint tick.

**MEASURED 2026-08-21, AND "STRICTLY WORSE THAN COMMITTING" IS NOT TRUE AT THE SHIPPED VALUES:**
2.024 pts/m without the delay, **2.976 with it, against a run's 3.111**. The delay adds 47 % and
leaves tap-sprinting **4.3 % cheaper per metre** than committing. GDD-03 §3.3 property 2 carries
the two candidate closures — neither of which is the integrator's, and the likely one is that a
real pawn cannot alternate at 4 Hz through `TUN-SPEED-RUN-RESOLVE` and the sprint double-tap.
`test_suspicion_tapsprint.gd` reports the gap rather than failing, and asserts the 47 % the delay
demonstrably buys.

### 2.1.1 Two amendments from US-0051, which built it

**`evaluate_tier` LETS A RISE SKIP A RUNG AND A FALL NOT.** The sketch above walks one rung per
tick in both directions, so a stunned player — `TUN-STUN-FORCES-EXPOSED` sets the scalar to 100
outright — would read **Noticed** for a tick before reaching Exposed. A rule that *forces* a tier
is not kept if it lands a tick late, and the same is true of `ABIL-WHISPERBOLT`'s wind-up.
**Nothing forces a tier downward**: the only ways down are decay and a blend crush, and a crush
takes 1.2 s — 36 ticks — so passing through Noticed on the way down is a real moment rather than
an artefact.

**`gain_rate()` IS PUBLIC, AND THAT IS WHAT KEEPS THE DELAY HONEST.** The owner has to know
whether a tick counted as a gain in order to advance `ticks_since_gain`, and a caller that
re-derived it could disagree with the integrator about what a gain was — arming the decay delay
on a different tick from the one that earned it. One function, one answer.

**AND GDD-03 §3.5's WORKED TIMELINE IS STALE, WHICH IS WHY NO TEST REPRODUCES IT.** US-0051's
test note asks for the 45-second timeline to within 0.1 points at every timestamp. That timeline
is driven by a **jog at +4/s**, and `TUN-SUSPICION-GAIN-JOG` is *deprecated with no successor*
(TUNABLES §19, 2026-08-12) along with the Jog rung itself. Re-run on the current ladder the same
actions cost +14/s and the player reaches **Exposed at 7.9 s** rather than brushing Noticed —
which inverts what the example teaches. Re-authoring a worked example is design prose and is the
owner's; the integrator is tested against §3.3, which is unambiguous and current.

### 2.1.2 The ladder lives in exactly one place, as of 2026-08-25

`scripts/pawn/` carried a **second, complete implementation** of everything in §2.1 from M1 —
`PawnState.suspicion_rate()` and twelve overrides, with a roof toll, a decay, a climb rate, a
mantle rate and a blend crush. **Nothing in the shipped game ever called any of it**, and four
unit-test files asserted it in detail, which is exactly what made it look maintained.

It was not merely a duplicate. It **disagreed**, because a pawn state cannot see the crowd and
has no memory between ticks:

| | `scripts/pawn/` | `SuspicionMath` |
|---|---|---|
| Standing alone in an empty plaza | **−8/s** (decays) | **−8/s** since ADR-0020 (`TUN-SUSPICION-GAIN-OPEN` is 0; it read **+6/s** here until 2026-09-15, which is the case the report from the controls described) |
| Tap-sprinting | free — no `TUN-SUSPICION-DECAY-DELAY` | the delay applies |
| `PASV-STILLNESS` | absent | `TUN-PASV-STILLNESS-MULT` |
| Decay above stroll | applied | refused (`TUN-SUSPICION-DECAY-SPEED-CEILING`) |

Opposite signs on the mechanic that makes an empty plaza dangerous. It is deleted, and
`test/arch/test_pawn_holds_no_suspicion_rule.gd` refuses a `suspicion_rate`, a write to
`suspicion`/`tier`/`active_sources`, and any `Tuning.suspicion` field other than
`TUN-BLEND-BREAK-ON-SPEED` — which is a state *transition* rather than a rate.

**`StunnedState.enter()` WAS THE WORST OF IT, BECAUSE IT WAS A WRITE.**
`ctx.suspicion = Tuning.suspicion.max_value` sat in code replayed during prediction
reconciliation — a client deciding its own gameplay state — and it *set* the value once where
TUNABLES §17 asks for it to be **held** at Exposed for `TUN-STUN-FREEZE`, so the decay it
re-armed began eating the punishment on the next tick. `SuspicionSystem` holds it after the
integrator now, which is a ceiling rather than a nudge.

**AND ONE DOCUMENTED RULE HAD TO BE CARRIED ACROSS.** GDD-02 §6.1 prices a **mantle** at
"+11.4 (climb rate × duration)" and a vault at nothing, and `PawnStateId.VAULT` is *both* — so
the state alone cannot say which. `SuspicionState.mantling` is that bit, and it sets the `CLIMB`
source rather than claiming a sixth: hauling yourself onto a ledge is climbing to anyone
watching, and the HUD word is honest for either.

### 2.2 Impulses

Instant sources are applied **outside** the integrator, once, at the event
([`../10_gdd/03_social_stealth.md`](../10_gdd/03_social_stealth.md) §3.2):

| Impulse | Value | Debounce |
|---|---|---|
| NPC bump | `TUN-SUSPICION-GAIN-NPC-BUMP` +15 | `TUN-SUSPICION-GAIN-NPC-BUMP-COOLDOWN` 0.8 s — one shove into a group is not five stacked charges |
| Loud ability | +40 | Per activation |
| Failed kill | +30 | Per attempt |
| Witnessed kill | +25 | Per kill, if any **player** had LOS at initiation |
| Invalid stun | +20 | Per attempt |

Impulses are drained at pipeline step 3, so ordering within a tick is deterministic regardless of
the order events fired.

### 2.2.1 Three amendments from US-0052, which built the system

**THE QUEUE IS THE SYSTEM'S, NOT `PawnContext`'s.** That object lives in `scripts/pawn/`, which
is replayed during prediction reconciliation — a client replaying twenty commands would walk a
queue of gameplay impulses twenty times, which is never-do #3 with a queue in front of it.
`SuspicionImpulses` holds them, which also makes the debounce a thing a test can *ask about*
rather than infer from a value.

**AN IMPULSE RE-ARMS `TUN-SUSPICION-DECAY-DELAY`.** `ticks_since_gain` means *ticks since this
player last did something suspicious*, and a shove is unambiguously that. Without the re-arm, a
bump taken by a player whose decay was already running is refunded from the tick it lands on —
and two players sitting at 15, one from running and one from a shove, would decay differently.
A decay curve that carried information about *how* the value was earned is a channel nothing in
the design intends.

**THE ORDER TWO IMPULSES ARRIVE IN CANNOT MATTER, AND THAT IS ARITHMETIC RATHER THAN
DISCIPLINE.** Every impulse is positive and the sum is clamped once, so `min(max, a + b)` is the
answer whichever came first. `SuspicionImpulses` refuses a negative value outright: a
*reduction* is decay's job or a blend's, and both have rules — the speed ceiling, the delay, the
linear crush — that an impulse would route around.

### 2.2.2 The active-source bitfield is the same decision as the gain

`active_sources` is a `u8` on the wire (NETWORK_PROTOCOL §4) and prints under the tier as the
words that answer *"why am I visible?"* — GDD-03 §13's failure mode 3 is **suspicion is opaque**,
and a player who cannot attribute their suspicion cannot learn from it.

**`SuspicionSources.of()` IS THE ONLY PLACE THOSE CONDITIONS ARE APPLIED**, and
`SuspicionMath.gain_rate()` returns the sum of the rates of exactly the bits it sets. Computing
the list separately would drift from the value it explains the first time a condition was
retuned — with no error, and with the symptom being a player who reads "sprinting" while the
number climbs because they are alone, and who then learns to stop reading the channel at all.
`test_suspicion_sources.gd` sweeps every combination of state × roof × alone × blending and
asserts the two agree, then asserts the sweep reached every bit.

### 2.3 Hysteresis

```gdscript
## Tier is entered at its threshold and exited TUN-SUSPICION-HYSTERESIS (5.0) below it.
## Without this, a player hovering at exactly 30.0 — which happens constantly,
## because 30.0 is where a slow climb crosses — flickers at 30 Hz. The visible
## result is a strobing tint; the ACTUAL result is that the tint stops being
## trustworthy information, and this game is an information economy. An unreliable
## channel is worse than a missing one.
static func evaluate_tier(value: float, current: int, t: SuspicionTuning) -> int:
    match current:
        Tier.ANONYMOUS:
            return Tier.NOTICED if value >= t.tier_noticed else Tier.ANONYMOUS
        Tier.NOTICED:
            if value >= t.tier_exposed:                        return Tier.EXPOSED
            if value <  t.tier_noticed - t.hysteresis:         return Tier.ANONYMOUS
            return Tier.NOTICED
        Tier.EXPOSED:
            if value < t.tier_exposed - t.hysteresis:          return Tier.NOTICED
            return Tier.EXPOSED
    return current
```

---

## 3. `SYS-BLEND`

### 3.1 Validation, every tick

A blend is not a state you enter and keep — it is a **condition re-validated every tick**. This
matters because the crowd moves: a pocket that had 5 NPCs can drop to 3 when a Startle scatters
it, and the player must stop being blended at that instant.

```gdscript
## Re-validated EVERY tick. A blend that silently keeps working after its
## conditions lapse is the "I thought I was hidden" bug class.
func _validate(ctx: MatchContext, pawn: PawnServer) -> bool:
    match pawn.blend_type:
        BlendType.POCKET:
            return ctx.crowd.npcs_within(pawn.position, Tuning.blend.pocket_radius) \
                   >= Tuning.blend.pocket_min_npc                       # 3.5 m, >= 4
        BlendType.GROUP:
            var slot := ctx.crowd.group_slot_of(pawn)
            return slot != null \
                   and pawn.position.distance_to(slot.position) <= Tuning.blend.group_slot_tolerance
        BlendType.PROP_STATIC, BlendType.PROP_CONCEAL:
            return pawn.velocity.length() <= 0.01
    return false

## Break conditions, checked before validation. Any true -> blend ends.
func _should_break(pawn: PawnServer) -> bool:
    return pawn.velocity.length() > Tuning.blend.break_on_speed \
        or pawn.took_damage_this_tick \
        or pawn.state_id == &"Stunned"
```

### 3.1.1 Four amendments from US-0053, which built it

**`BlendSystem` IS NOT A `GameSystem`, AND §5's SIGNATURE IS AMENDED.** `MatchDirector` permits
**one system per stage** and refuses a second with a log error. §1's diagram draws blend
resolution as *step 1 inside the `SYS-SUSPICION` box*, and TDD-01 §4.1's rationale for
*crowd before suspicion* is already written as "…**and blend-pocket validity depends on NPC
positions**" — so the blend belongs to stage 4 rather than to a stage of its own. It is a pure
`RefCounted` that `SuspicionSystem` owns and resolves first, which is the same shape as
`ContractCycle` under `ContractSystem` and `SnapshotDelta` under `SnapshotBuilder`, and it keeps
the decision askable in a test with no director present.

**ENTERING IS NOT YET BLENDED AND LEAVING IS NO LONGER BLENDED.** §4.1 says entry is 0.35 s
during which "you are vulnerable and visibly transitioning", so the crush cannot have started —
a player would otherwise be paid for a commitment they have not finished making. `BlendRecord`
carries a four-value phase (`OUT ENTERING HELD LEAVING`); **the phase is not on the wire**, which
carries the *kind* only, because `EVT-BLEND-STATE-CHANGED` and `blend_state:u4` both name the
five kinds and nothing else.

**A BREAK IS NOT AN EXIT.** US-0053's sixth criterion says a scattered pocket ends the blend
**that tick**, so a break has no 0.30 s of standing up. A blend that is being *left*, by
contrast, is no longer re-validated: the crowd walking off during those 0.30 s must not convert a
clean exit into a break.

**THE SLOT WALKS AND THE SERVER NEVER MOVES THE PAWN.** The group blend *judges* rather than
steers. Driving a blended player toward their formation slot from the server would put it in charge
of a position the client predicts, and every tick of the blend would be a reconciliation. **Since
2026-10-09 the client walks the player instead** (US-0107, as the reference does): it writes the
commands a perfect stick would, toward `blend_slot` in the own block, marked `InputBits.FOLLOW` —
commands are what the server simulates and a replay re-feeds, so nothing drifts. *This paragraph
said until then that a slot that dragged you along would take the agency §4.1.2 trades for
mobility; the owner chose the reference's carrying, and touching the stick still hands it back.*

### 3.2 The blend-score grace window

`TUN-BLEND-SCORE-GRACE` 1.0 s (30 ticks). A player may initiate a kill up to one second after
leaving a blend and still earn `SCORE-BLENDED` (+200).

```gdscript
## Set on blend exit; decremented each tick. KillSystem reads it at initiation.
## This is what makes the blend-then-strike play legible and reliable rather
## than frame-perfect — the single most valuable bonus in the game must not
## depend on 33 ms of timing.
BlendRecord.grace_ticks = Tuning.ticks(&"TUN-BLEND-SCORE-GRACE")
```

**IT ARMS ON ANY EXIT FROM `HELD`, INCLUDING A BREAK** (US-0053). The alternative — only a
deliberate exit qualifies — hands a hunter a way to deny +200 by sprinting past a pocket and
scattering it, which *pays* the reckless approach the whole design exists to charge for. A player
who was blended a second ago was blended. An interrupted **entry** arms nothing: pressing the key
near a crowd and being scattered 0.1 s later is not a blend, and crediting it would make the
bonus reachable by tapping.

### 3.3 Concealment prop capacity

`TUN-BLEND-PROP-CAPACITY` is 1. The prop is a **claimable resource**, so occupancy is
server-owned state and a second player's request is refused with distinct feedback rather than
silently failing.

`TUN-BLEND-PROP-EXIT-VULN` 0.5 s prevents door-flickering to dodge a kill attempt.

---

## 4. `SYS-DETECTION`

### 4.1 The render-state rule

For every ordered pair of players (observer **O**, subject **S**) — 30 pairs at 6 players:

```gdscript
## THE anonymity rule. Computed server-side, per observer, every tick.
## A client NEVER computes another player's render state.
func render_state(o: PawnServer, s: PawnServer, cycle: ContractCycle) -> int:
    if s.tier == Tier.ANONYMOUS:
        return RenderState.PLAIN
    if cycle.contract_of(o.peer_id) == s.peer_id:
        return RenderState.HARD if s.tier == Tier.EXPOSED else RenderState.TINTED
    if cycle.contract_of(s.peer_id) == o.peer_id and s.tier == Tier.EXPOSED:
        return RenderState.HARD                    # your pursuer, if reckless
    return RenderState.PLAIN
```

**Three consequences that must be preserved:**

1. **Suspicion is not a broadcast.** A player at 95 suspicion is `PLAIN` to everyone except
   their hunter and, if Exposed, their prey. At 6 players, four of five observers see nothing.
   This is what stops the game collapsing into "everyone converges on the visible player".
2. **The relationship determines the channel.** The same player at the same suspicion is
   rendered differently to different observers *simultaneously*. This is a per-observer field in
   the snapshot, not a material swap on a shared mesh.
3. **Exposed cuts both ways.** Visible to your hunter *and* to your prey. Recklessness is
   punished twice by one mechanic.

`test_render_state_per_observer.gd` asserts all three.

#### 4.1.1 Three amendments from US-0055, which built it

**IT READS THE ANNOUNCED CONTRACT, NEVER THE GRAPH'S.** `SYS-CONTRACT` repairs the cycle in the
tick a death resolves and holds the *announcement* for `TUN-CONTRACT-REASSIGN-DELAY`. Rendering
from `cycle.contract_of()` would put a tint on a player the hunter has not been given yet — the
silhouette arriving before the Compass, and the breath worth nothing.
`MatchContext.announced_contracts` is that view, and it is `ContractSystem`'s own map adopted by
reference rather than mirrored, so the two cannot drift.

**THE MATRIX COSTS NO RAYCASTS AT ALL.** §4.3's ladder is written as though the render state
needed one; it does not. §2.1's rule is `tier × relationship` and nothing else, and §2.3 draws
the Exposed outline *through* geometry — so occlusion must not gate it. The 2–6 raycasts §4.3
budgets belong to the Compass lock and `SCORE-FOCUS`, which are US-0058's and US-0064's.
`DetectionSystem.raycasts_last_tick` publishes the number rather than assuming it.

**A NOTICED PURSUER IS `PLAIN` TO THEIR PREY**, which §4.1's sketch does not say either way and
§9 question 1 answers: a tint at Noticed would let prey track a merely-Noticed hunter
continuously, making the 15 m warning radius meaningless. `HARD` at Exposed is the whole of what
prey ever see.

### 4.2 Line of sight

**One query, used by everything**, so that `SCORE-FOCUS`, the Compass lock and Cinderfall
occlusion can never disagree:

```gdscript
## The ONLY line-of-sight query in the project.
## Blocked by: world geometry; active Cinderfall volumes only while TUN-CINDERFALL-BLOCKS-LOS is on, which it is not since ADR-0023.
## NOT blocked by: NPCs, other players, corpses.
func has_los(from: Vector3, to: Vector3, at_tick: int = -1) -> bool
```

> **NPCs do not block line of sight.** Counterintuitive and deliberate. If NPCs occluded LOS, a
> dense crowd would be *mechanically* opaque and the skill of picking a person out of a crowd
> would be replaced by a visibility calculation. The crowd must hide you by being **confusing**,
> never by being **solid**. That is the difference between social stealth and cover shooting.

`at_tick >= 0` rewinds for kill/stun validation (ADR-0010); otherwise the query is current.

**`clear_line(from, to)` IS THE BODY-TO-BODY FORM AND IS WHAT EVERY CALLER OUTSIDE THIS FILE
WANTS** (ADR-0015). It lifts both endpoints to `sight_point` and calls `has_los`. `RewoundWorld`
and `PawnContext` both hold **feet**, and a foot-to-foot ray along a street hits the floor at the
first slope — so a caller that forgets the lift gets a world with no line of sight in it, which
looks exactly like a rule that works and refuses everything. It lives here rather than at each
call site for that reason, and it adds **no second ray site**: `has_los` is still the only one.

**KILL VALIDATION IS ITS THIRD CALLER, AS OF 2026-08-27** — the Compass lock (US-0058), the
witnessed-kill check (US-0060) and now `SYS-KILL`'s target selection (ADR-0015). `SYS-STUN` is
deliberately **not** a caller: a sight gate there would be a weakening, which never-do #13
forbids.

**THE REWOUND FORM IS REFUSED RATHER THAN FAKED** (US-0056). Geometry does not move, so a rewound
query against the world alone answers exactly as a current one — and would *look* correct while
the players it is really about sat at today's positions. `RewoundWorld` carries those and
`SYS-KILL` (US-0060) is what pairs the two. Until then `has_los` returns false, logs, and counts
the refusal in `rewinds_refused`, because a caller quietly receiving `false` for a whole match
would look like a world with no line of sight in it.

**THE MASK IS THE RULE, NOT A FILTER.** The query masks `WORLD` (layer 1) alone, and NPCs,
players and corpses all sit on `PAWN`/`NPC` — so it cannot see them however a caller writes it.
`test_los_single_query.gd` refuses a second raycast anywhere under `scripts/systems/`,
`scripts/net/` or `scripts/server/`, and asserts the chokepoint still casts, so the guard cannot
pass by the query having been deleted.

**AND CINDERFALL IS A SPHERE, NOT A BODY.** `TUN-CINDERFALL-BLOCKS-LOS` is honoured by testing
the *segment* against `TUN-CINDERFALL-RADIUS` — a cloud between two players touches neither, which
is the point of area denial. Putting a `StaticBody3D` on the `WORLD` layer for four seconds would
also block the traversal probes, so a player could vault a cloud.

### 4.3 Cost control

30 ordered pairs × (distance + LOS raycast) per tick would be 30 raycasts at 30 Hz. Reduced by
early-outs, cheapest first:

```
for each ordered pair (O, S):
    if S.tier == ANONYMOUS:                    continue   # ~70% of pairs, no raycast
    if not (contract(O)==S or contract(S)==O): continue   # ~60% of the remainder
    if distance > COMPASS_RANGE_MAX (60 m):    continue
    # only now consider a raycast, and only for lock progression
```

**MEASURED 2026-09-01, AND THE CEILING IS NOW REACHABLE.** US-0097 moved the cast from the lock's 25° cone to the chase's 90° one, because a cast gated on the narrower test leaves the chase blind through two thirds of its own. `test_pursuit_raycast_budget.gd` puts the worst case at **6 casts per tick for a six-player lobby with every player at Noticed** — the top of the band below rather than the middle of it — and at 35° off axis the chase spends **six where the lock alone would have spent zero**. A hunter facing away still spends nothing, which is the early-out that keeps the ordinary case cheap.

In practice **2–6 raycasts per tick**, not 30, because most players are Anonymous most of the
time — which is the game working.

### 4.4 The prey warning

```gdscript
## The prey's ONLY warning, and the single most important feedback in the game.
func _evaluate_warning(prey: PawnServer, pursuer: PawnServer, tick: int) -> bool:
    if pursuer.tier < Tier.NOTICED:                                    return false
    if prey.position.distance_to(pursuer.position) > Tuning.compass.warn_radius:  return false
    if tick - prey.last_warning_tick < Tuning.ticks(&"TUN-COMPASS-WARN-COOLDOWN"): return false
    prey.last_warning_tick = tick
    return true
```

**AMENDED 2026-08-26 (ADR-0013, built US-0059). The payload is a bearing and a distance
bucket.** It was a tick and nothing else, with the protocol making direction *unimplementable*
rather than merely disabled; the reference marks a revealed pursuer with direction and range, so
`TUN-COMPASS-WARN-GIVES-DIRECTION` is `true` and there are two fields.

**What is unimplementable now is an identity**, and that is the half worth keeping: no persona,
no wire slot, no colour. `test_warning_names_nobody.gd` refuses one on the RPC *and* in this
document's own catalogue row; `test_prey_warning_signal_arity.gd` refuses one on the event bus.
A persona here would collapse the crowd from seventy-eight candidates to one, permanently and
for free — and it would hand over the identity of somebody the recipient has no relationship
with, which is GDD-03 §8.5's *who their pursuer is* row. **ADR-0021 did not touch that row**:
it struck the one about your own *contract*'s persona, which you are told from assignment.

**The sketch above is superseded in one more way**: `prey.last_warning_tick` is not a field on
the pawn. `PawnContext` is replayed during prediction reconciliation, so a cooldown stamped
there would be walked once per replayed command — the same reason the impulse queue moved onto
`MatchContext` in §2.2. It lives in `PreyWarning`, which `SYS-DETECTION` owns.

**The tier gate has three consequences:**

1. A competent hunter never triggers it. An Anonymous hunter can stand at conversational
   distance behind you indefinitely. The most dangerous approaches are silent.
2. The warning's *absence* is also information — but unreliable information, which is perfect.
3. **Everyone it warns about is stunnable** (TUNABLES invariant §17.7). Until ADR-0022 A, 2026-10-01
   it was the same threshold as the stun gate; since then any pursuer can be stunned, so the
   warning is a subset of the stunnable and still an instruction: *turn around and stun*.

### 4.4.0 As built (US-0059), and one thing a falsification pass found

**IT COSTS NOTHING, BECAUSE IT RIDES A PASS THAT WAS ALREADY LOOKING.** `_resolve_pair` already
computes `hunted_by` for the render state, which is exactly the relationship the warning is
about. The evaluation is a distance, a tier comparison and a cooldown lookup on the pairs the
early-out ladder has already admitted — no second pass, no raycast, and `raycasts_last_tick`
is unmoved.

**THE BEARING IS WOBBLED, ON THE SAME RULE THE HUNTER'S OWN READING USES.** GDD-03 §9.1 puts
this marker on the same Compass ring, and one ring must have one rule: a prey whose warning
arrow was exact while their hunting arrow drifted would learn that the instrument means two
different things depending on which way it points. The phase is keyed on the **pursuer**, so
the lie told about one hunter is uncorrelated with the lie told about the next — US-0057's
reason for mixing the phase rather than using an id raw. It conceals nobody and is not meant
to: at `TUN-COMPASS-WARN-RADIUS` the wobble is about a metre of lateral error.

**AND THE COOLDOWN RE-ARMS WHEN THE PURSUER CHANGES**, which no document asked for and which is
`CompassLock`'s own lesson from US-0058 in a second place. Keyed on the prey alone, a repair
handing them a new pursuer would leave the new one **silenced for up to
`TUN-COMPASS-WARN-COOLDOWN`** — 2.5 s of the prey's only warning, suppressed by a relationship
that no longer exists.

**THE TIER GATE IN `_consider_warning` IS UNREACHABLE-AS-DIFFERENT, AND IT IS KEPT ANYWAY.**
Invariant §17.8 pins `TUN-COMPASS-WARN-MIN-TIER` equal to `TUN-SUSPICION-TIER-NOTICED`, so no
profile `Tuning.adopt()` accepts can separate "at or above the warn floor" from
`_resolve_pair`'s Anonymous early-out. **A planted `>= ANONYMOUS` leaves every test green** —
measured while falsifying US-0059's guards, not assumed. It is not deleted because the rung
above is an early-out *for cost*, and resting the warning's correctness on a performance
optimisation means widening the ladder later would start warning prey about Anonymous pursuers
with nothing failing. `test_warning_tier_gate.gd` carries the tripwire and says what it cannot
see.

### 4.4.1 The bearing and the pulse, as built (US-0057)

`CompassMath` is pure Core; `SYS-DETECTION` makes **one reading per hunter** into
`MatchContext.compass` at steps 9-10 of §1's pass, and `SnapshotBuilder` reads it five stages
later. The Compass belongs to detection rather than to a stage of its own for the same reason the
blend belongs to suspicion: it is about the observer's *contract*, which is the relationship the
render state is already computed from, and a tick of lag would be a cone pointing at where the
contract was.

**THE CURVE REPRODUCES TUNABLES §4.2 TO 0.40 ms**, worst case across all twelve published rows,
against US-0057's 1 ms criterion. `test_compass_curve.gd` asserts every row rather than the
formula's shape - `pow(t, 2.2)` instead of `pow(t, 1/2.2)` is still monotone, still bounded by
the same two tunables, and exactly backwards. Measured, the rate gradient is **58x steeper close
in than far out** (0.4593 against 0.0079 Hz/m), which is the asymmetry §8.2 is written about.

**THE BEARING IS WORLD, NOT CAMERA-RELATIVE, AND THAT IS NOT A DEVIATION FROM US-0057's THIRD
CRITERION.** The *cone* is camera-relative; the client rotates the arc by its own yaw every
rendered frame, because it knows that yaw exactly. A camera-relative bearing computed server-side
would lag the mouse by the round trip on the one HUD element that must track the player's head.
What the server owns is the **wobble**, which is gameplay: two players standing together must be
lied to identically or they could compare notes and average the lie away.

**THE DISTANCE IS A BUCKET BEFORE IT LEAVES THE SYSTEM.** `Quantise.BUCKET_STEP` 0.5 m, a *wire*
quantisation declared in NETWORK_PROTOCOL §4 beside the centimetre and the degree rather than a
`TUN-`: what the design tunes is `TUN-COMPASS-RANGE-MAX` and the curve the client computes from
the bucket. Nothing downstream ever holds the exact metres, so the rule lives in the value rather
than in whoever reads it next.

**AND A MISSING READING MEANS "NO CONTRACT", NOT "DUE NORTH AT ZERO METRES".**
`CompassBoard.NO_CONTRACT` is **255 rather than 0**, because bucket 0 is a real reading - it is
what a hunter standing on top of their contract gets, and the one moment in a hunt where being
wrong matters most. During `TUN-CONTRACT-REASSIGN-DELAY` a killer has no announced contract and
therefore no Compass at all, which is what makes the breath a breath.

**THE READING COSTS NO RAYCAST.** Line of sight gates the **lock** (§4.5), not the bearing: a
Compass that stopped pointing whenever the contract stepped behind a stall would stop pointing
for most of a hunt.

### 4.5 Compass lock progression

```gdscript
func _advance_lock(hunter: PawnServer, target: PawnServer, dt: float) -> void:
    var can_lock := _within_cone(hunter, target, Tuning.compass.lock_cone) \
        and hunter.position.distance_to(target.position) <= Tuning.compass.lock_range \
        and has_los(hunter.eye_position(), target.center_position())

    var rate := 1.0 / Tuning.compass.lock_fill_time                    # 1.6 s
    if hunter.has_passive(Ids.PASV_COLDREAD):
        rate *= Tuning.passives.cold_read_mult                         # 1.30

    if can_lock:
        hunter.lock_fraction = minf(hunter.lock_fraction + rate * dt, 1.0)
        if hunter.lock_fraction >= 1.0 and _reveal_off_cooldown(hunter):
            _grant_reveal(hunter, target)                              # 1.5 s silhouette
            hunter.portrait_revealed = true                            # PERMANENT for this contract (ADR-0021: a lock fact)
    else:
        # Drains 1.4x faster than it fills: peeking repeatedly is strictly worse
        # than committing to one clear view — which pushes the hunter toward
        # standing still and watching, which also keeps their suspicion at zero.
        hunter.lock_fraction = maxf(
            hunter.lock_fraction - rate * Tuning.compass.lock_decay_rate * dt, 0.0)
```

**Why 1.6 s specifically:** deliberately longer than one NPC stride cycle (~1.1 s at
`TUN-CROWD-NPC-SPEED-STROLL`). A lock cannot be completed through the incidental gaps in a
walking group — the target must be genuinely, continuously visible. A shorter fill would let
hunters lock through crowds, which would make the crowd cosmetic.

### 4.5.1 As built (US-0058), and one thing the documents do not settle

`CompassLock` is pure and holds the arc, the reveal window, the cooldown and the portrait;
`SYS-DETECTION` supplies the yes-or-no its conditions come to. That split is what lets the
progression be exercised against any pattern of interruption without standing a district up.

**THIS IS `has_los()`'s FIRST CALLER**, and the raycast is last in the ladder on purpose: the
cone is one angle comparison and the range is a number already computed for the bearing, so a
hunter looking the wrong way costs nothing. Measured, a hunter facing away spends **zero**
raycasts and one watching their contract spends **one**, against §4.3's budget of 2-6.

**THE CONE IS GATED ON THE HUNTER'S OWN YAW, NOT ON THE COMPASS BEARING.** The bearing carries
`TUN-COMPASS-CONE-WOBBLE`'s lie; gating the lock on it would mean a hunter aiming at the drifted
cone fails to lock a contract standing exactly where they are pointing. The wobble is a *display*
of imprecision, never a change to where anybody is.

**THE ARC IS NOT RESET ON COMPLETION.** §4.5's sketch already implies this and it is worth
stating: a hunter holding a clear view keeps a full arc, and what stops the target being
permanently outlined is `TUN-COMPASS-REVEAL-COOLDOWN`, not the arc emptying. Resetting it would
make every re-reveal cost another 1.6 s of standing still, which is a much harsher rule than
§8.4 argues for.

**AND THE ARC RESETS ON REASSIGNMENT, SEPARATELY FROM THE PORTRAIT.** `CompassLock` tracks which
contract the *arc* belongs to as well as which one the portrait was earned for. The first version
inferred the reassignment from the portrait alone, so a hunter who had half-filled an arc and
never completed it carried that half onto their next contract — progress toward picking
somebody they had stopped hunting out of the crowd, for free. `NOBODY` is deliberately **not** a
reassignment: the `TUN-CONTRACT-REASSIGN-DELAY` breath would otherwise destroy a latch earned
before it. (Since ADR-0021 the latch is a *lock-completion* fact, not an identification.)

### 4.5.2 ~~A leak in the protocol that ASM-0030 depends on~~ — CLOSED 2026-09-22 by ADR-0021

**There is no leak, because there is nothing left to leak.** ADR-0021 voided ASM-0030: the
hunter is told their contract's persona from assignment, as the reference shows the target's
picture from the start, and the crowd's protection is the clone system rather than a hidden
persona. `NET-S2C-PLAYER-JOINED`'s `persona:u8` joined with `NET-S2C-CONTRACT-ASSIGNED` now
hands a client something it is **supposed** to have. Owner decision 4 closed with it.

**What is still true is a build state rather than a rule**: no player has a persona
server-side until US-0078's lobby, so nothing carries one today. When it does, the cheapest
route is for the persona to travel *with the contract* on `NET-S2C-CONTRACT-ASSIGNED` — one
byte and a `PROTOCOL_VERSION` bump — rather than being joined out of a lobby message, because
the portrait's reset is the contract's own event.

*The original note follows, because a section that vanishes invites somebody to re-open the
question.* It read: the two messages can be joined to read the contract's persona with no
lock, which defeats ASM-0030, contradicts GDD-03 §8.5, §5's own "not sent" table and
a checklist line in NETWORK_PROTOCOL; neither message is implemented, so nothing leaked; the
candidate fixes were (1) `NET-S2C-PLAYER-JOINED` carries no persona and the client reads the
mesh, or (2) personas are sent for everyone except the recipient's contract.

---

## 5. Interfaces

**`SuspicionSystem` AS BUILT** (US-0052). It has no `value_of`/`tier_of`: the value and the tier
live on `PawnContext`, which is what `SnapshotBuilder` reads, and a copy held in the system would
be a second authority for the number the whole social layer is judged against.

```gdscript
class_name SuspicionSystem extends GameSystem
signal tier_changed(peer: int, tier: int, sources: int)
var impulses := SuspicionImpulses.new()          ## queue() / bump() / drain()
func stage() -> StringName                        ## &"suspicion"
func tick(ctx: MatchContext, dt: float) -> void
func report_npc_bump(peer: int, ctx: MatchContext) -> bool   ## no caller — see below

## **NOT a GameSystem** — see §3.1.1. One system per stage, and the blend is step 1
## of the suspicion pass. `SuspicionSystem.blend` is the instance.
class_name BlendSystem extends RefCounted
signal blend_changed(peer: int, kind: int)                ## EVT-BLEND-STATE-CHANGED, server half
func request(peer: int, ctx: MatchContext) -> int         ## the kind taken, or NONE — never silence
func report_damage(peer: int, ctx: MatchContext) -> void  ## breaks; never absorbs
func forget(peer: int, ctx: MatchContext) -> void         ## releases the formation slot too
func resolve(ctx: MatchContext) -> void                   ## step 1 of the suspicion pass
func is_crushing(peer: int) -> bool                       ## feeds SuspicionState.blending
func wire_kind(peer: int) -> int                          ## the snapshot's blend_state:u4
func grace_ticks_remaining(peer: int) -> int              ## read by KillSystem for SCORE-BLENDED

class_name DetectionSystem extends GameSystem
func render_state(observer: int, subject: int) -> int
func has_los(from: Vector3, to: Vector3, at_tick: int = -1) -> bool
func lock_fraction(hunter: int) -> float
func warning_fired_this_tick(prey: int) -> bool
```

---

## 6. Files this chapter creates

**AUDITED 2026-08-25 AGAINST THE REPOSITORY.** Three of the six paths in the original table were
wrong — the suspicion files live under `scripts/core/suspicion/` and `scripts/systems/suspicion/`
rather than loose in `core/math/` and `systems/`. A table that names a path nothing occupies is
trap 14's shape, and the claim is worse than the absence because it stops anybody checking.

| Path | Purpose | State |
|---|---|---|
| `scripts/core/suspicion/suspicion_math.gd` | Pure integrator + tier evaluation (§2) | **Built**, US-0051 |
| `scripts/core/suspicion/suspicion_state.gd` | `SuspicionState` input struct | **Built**, US-0051 |
| `scripts/core/suspicion/suspicion_sources.gd` | The `active_sources` bitfield (§2.2.2) | **Built**, US-0052 |
| `scripts/core/suspicion/suspicion_impulses.gd` | The impulse queue and the bump debounce (§2.2) | **Built**, US-0052 |
| `scripts/systems/suspicion/suspicion_system.gd` | `SYS-SUSPICION` | **Built**, US-0052 |
| `scripts/core/blend/blend_kind.gd` | The five kinds, as `blend_state:u4` | **Built**, US-0053 |
| `scripts/core/blend/blend_record.gd` | One player's blend: kind, phase, grace | **Built**, US-0053 |
| `scripts/systems/blend/blend_system.gd` | `SYS-BLEND` | **Built**, US-0053 |
| `scripts/systems/detection/detection_system.gd` | `SYS-DETECTION` and the one LOS query | **Built**, US-0055/0056 |
| `scripts/systems/detection/cinderfall_volumes.gd` | Who a cloud holds (ADR-0023), and — only while `TUN-CINDERFALL-BLOCKS-LOS` is on, which it is not since ADR-0023 — the only occluder that is not geometry | **Built**, US-0056; caster and `catches` US-0104 |
| `scripts/core/detection/render_state.gd` | `RenderState` enum and the anonymity rule | **Built**, US-0055 |
| `scripts/core/detection/render_matrix.gd` | Per-observer states for one tick | **Built**, US-0055 |
| `scripts/core/compass/compass_math.gd` | The pulse curve and the wobbling cone (§8.2-8.3) | **Built**, US-0057 |
| `scripts/core/compass/compass_board.gd` | One reading per hunter for one tick | **Built**, US-0057 |
| `scripts/core/compass/compass_lock.gd` | The arc, the reveal window, the cooldown and the per-contract lock-completion latch (ASM-0030's portrait until ADR-0021) | **Built**, US-0058 |
| `scripts/core/compass/prey_warning.gd` | The prey warning's re-trigger cooldown, and the pursuer-change that defeats it (§4.4.0) | **Built**, US-0059 |

---

## 7. Test hooks

**AUDITED 2026-08-25.** Twenty-three rows, of which **eight are files that exist**. Two named
tests were never written under those names and their property is asserted elsewhere; the other
thirteen belong to systems M4 has not built. Recorded here rather than left as claims, because
trap 14's whole cost is that the claim stops anybody checking.

| Test | Asserts | State |
|---|---|---|
| `test_suspicion_math.gd` | ~~Reproduces the GDD-03 §3.5 worked 45 s timeline~~ — **the timeline is stale** (§2.1.1). Asserts §3.3's eight properties instead | **Built**, US-0051 |
| `test_suspicion_exclusive.gd` *(no such file)* | Gain and decay never both apply in one tick | **Never written.** It is `test_suspicion_math.gd`'s first two tests |
| `test_suspicion_tapsprint.gd` | 4 Hz sprint/stroll alternation yields **higher** suspicion per metre than continuous running | **Built** and `pending`: 4.3 % cheaper, not higher (§2.1) |
| `test_suspicion_additive.gd` *(no such file)* | Sprint + roof + open = 49/s → Exposed in 1.4 s | **Never written.** It is `test_suspicion_math.gd`'s `test_sources_sum_additively` |
| `test_suspicion_sources.gd` | `gain_rate()` equals the sum of the bits `of()` sets, over every combination | **Built**, US-0052 |
| `test_roof_toll.gd` | The 18/s toll applies regardless of speed, is added rather than swapped, and blocks decay | **Built** US-0020, re-authored against `SuspicionMath` 2026-08-25 |
| `test_pawn_holds_no_suspicion_rule.gd` | `scripts/pawn/` declares no rate, writes no mirrored field and reads no threshold | **Built**, arch guard, 2026-08-25 |
| `test_suspicion_hysteresis.gd` | No tier oscillates faster than 1 Hz under any input pattern | **Built**, US-0051 |
| `test_suspicion_impulse_debounce.gd` | Five NPC bumps in 0.5 s apply one impulse; five spaced a cooldown apart apply five | **Built**, US-0052 |
| `test_suspicion_system.gd` | The world is read from this tick's hash; the value reaches the pawn; a crossing is announced once | **Built**, US-0052 |
| `test_suspicion_is_never_predicted.gd` | No client file computes a suspicion value or writes a mirrored field | **Built**, US-0052 |
| `test_suspicion_is_wired_into_the_server.gd` | The system is in `server_root.tscn` **and registered** | **Built**, US-0052 |
| `test_blend_revalidated.gd` | A pocket dropping below 4 NPCs breaks the blend **that tick** | **Built**, US-0053 |
| `test_blend_grace.gd` | A kill initiated 0.9 s after blend exit earns `SCORE-BLENDED`; at 1.1 s it does not | **Built**, US-0053 |
| `test_blend_prop_capacity.gd` | A second player's request on an occupied prop is refused with feedback | US-0054 |
| `test_blend_group_slot.gd` | The reserved fifth slot is claimable once; drifting past 0.8 m breaks it; nothing moves the pawn | **Built**, US-0053 |
| `test_blend_not_cover.gd` *(no such file)* | A blended pawn can be killed and stunned normally | **Never written as such.** Its live half is `test_blend_revalidated.gd`'s damage and stun cases: the blend *breaks* rather than absorbing. The rest needs `SYS-KILL` |
| `test_render_state_per_observer.gd` | One player at suspicion 100: bystanders get `PLAIN`, hunter gets `HARD`, prey gets `HARD` | **Built**, US-0055 |
| `test_detection_system.gd` | The pass reaches every ordered pair, reads the *announced* contract, and spends no raycast | **Built**, US-0055 |
| `test_los_ignores_npcs.gd` | A wall of 10 NPCs between two players does not block LOS | **Built**, US-0056 |
| `test_los_single_query.gd` | **Source scan:** nothing under `systems/`, `net/` or `server/` raycasts but `DetectionSystem` | **Built**, US-0056. The *consumers* half waits for US-0058 and US-0064 |
| `test_warning_tier_gate.gd` | An Anonymous pursuer warns nobody at **any** of five ranges; a Noticed pursuer at 14 m warns the prey and not the pursuer; the bearing is inside the wobble; the distance is a bucket | **Built**, US-0059. **Its ring is four players**, because a three-player cycle has no strangers — the first version read one warning where it expected none, which is `test_detection_system.gd`'s US-0055 finding in a second place |
| ~~`test_warning_payload_empty.gd`~~ *(no such file)* | The payload is empty | **Superseded by ADR-0013.** The payload is a bearing and a bucket now; what needed asserting was that neither *names* anybody, so it was written as `test/arch/test_warning_names_nobody.gd` instead — across the RPC signature, the field count, the catalogue row and `rpc_id` versus `rpc` |
| `test_warning_cooldown.gd` | Five seconds of a held chase produce the tuned number of stings rather than 150; a **new pursuer** defeats the cooldown; a refused warning arms nothing; a departed peer leaves nothing behind | **Built**, US-0059 |
| `test_warning_thresholds_match.gd` *(no such file)* | `TUN-STUN-MIN-TIER <= TUN-COMPASS-WARN-MIN-TIER` (invariant §17.7; was `==` until ADR-0022 A, 2026-10-01) | **Never written under this name.** It is `test_prey_warning_signal_arity.gd`'s `test_the_tier_gate_is_still_what_makes_a_good_hunter_invisible`, which asserts the two thresholds and that the warn floor is above Anonymous |
| `test_compass_curve.gd` | Every row of TUNABLES §4.2 within 1 ms - measured worst case 0.40 ms | **Built**, US-0057 |
| `test_compass_cone.gd` | The wobble is deterministic, bounded by its amplitude, and out of step between contracts | **Built**, US-0057 |
| `test_compass_readings.gd` | One reading per hunter with an *announced* contract, bucketed, no raycast | **Built**, US-0057 |
| `test_lock_through_crowd.gd` | A lock cannot complete through a walking group's incidental gaps; the cone, the range and the raycast ladder | **Built**, US-0058 |
| `test_lock_decay_faster.gd` | A broken lock drains 1.4x faster than it filled — **and a 55 % duty cycle still never completes**, which is what pins 1.4 rather than merely "at least 1.0" | **Built**, US-0058 |
| `test_portrait_permanent.gd` | Portrait stays revealed after the 1.5 s reveal ends, and resets on reassignment | **Built**, US-0058 |

---

## 8. Performance budget contribution

Against `TUN-PERF-GAMEPLAY-BUDGET` 2.0 ms (client mirror) and
`TUN-PERF-SERVER-TICK-BUDGET` 8.0 ms.

| Item | Budget | Notes |
|---|---|---|
| **Server**, per tick | | |
| Suspicion integration (6 pawns) | ≤ 0.05 ms | Pure arithmetic |
| Nearest-NPC query (6 pawns) | ≤ 0.15 ms | Spatial hash from `CrowdDirector`, not a physics query |
| Blend validation (6 pawns) | ≤ 0.10 ms | Same spatial hash |
| Render-state matrix (30 pairs, early-outs) | ≤ 0.08 ms | Most pairs exit on the tier check |
| LOS raycasts (2–6 typical) | ≤ 0.20 ms | |
| Lock progression | ≤ 0.03 ms | |
| **Server total** | **≤ 0.61 ms** of 8.0 ms | |
| **Client**, per frame | | |
| Mirror application + tier transition lerp | ≤ 0.05 ms | Client computes nothing here |
| **Client total** | **≤ 0.05 ms** | |

**The nearest-NPC query is the item to watch, and US-0052 built it against the shared hash rather
than a physics query** — `test_suspicion_is_wired_into_the_server.gd` refuses `intersect_shape`,
`intersect_ray` and `PhysicsServer3D` anywhere in the system, because a shape query would be a
second answer to a question the grid already holds, six times a tick, against a world the grid
was built from at the top of the same tick. **Neither server row is measured yet**: the whole
suspicion stage is well inside `test_server_tick_budget.gd`'s 2.27 ms maximum for six pawns and
the full crowd, and separating 0.05 ms out of that needs a profiler this project does not have.

A naive O(pawns × NPCs) scan is 540 distance checks per tick. The spatial hash from [`08_crowd_system.md`](08_crowd_system.md) §6 reduces
this to a handful of bucket lookups, and it is shared with blend validation and Startle
propagation.

---

## 9. Open questions

| # | Question | Position | Needed by |
|---|---|---|---|
| 1 | Should the **Noticed** tint be visible to the prey as well as the hunter, giving a graduated warning instead of a cliff? | **No** for MVP. It would let prey track a Noticed hunter continuously, making the 15 m warning radius meaningless and handing prey a tracking tool | M4 |
| 2 | `TUN-SUSPICION-GAIN-WITNESSED-KILL` (+25) is an addition beyond the brief, added to give theatre spaces mechanical weight. | Keep, measure at M4. It can be set to 0 to disable with no other change | M4 |
| 3 | LOS uses a single centre-to-centre ray. Should it sample multiple points (head, torso, feet) so a player half-behind cover is partially occluded? | Single ray for MVP. Multi-sample triples the cost for a nuance that mostly affects lock progression, where the 1.6 s fill already forgives brief breaks | M5 |
| 4 | Should `PawnContext`'s server-authoritative fields (`suspicion`, `tier`, `active_sources`, `blend_state`) move to a separate mirrored object, so predicting them is structurally impossible rather than merely forbidden? | **Still open, and US-0052 bought most of the value without moving them.** `PredictedState` has nowhere to put gameplay state and `test_suspicion_is_never_predicted.gd` asserts both that and the absence of any client-side write. What a separate object would additionally buy is that a *server* system could not write them from the wrong stage, which nothing has yet tried to do | M4 |
| 5 | Nothing calls `SuspicionSystem.report_npc_bump()`, because `npc_server.tscn` and `pawn_server.tscn` both mask `WORLD` only — a pawn and an NPC pass through each other and there is no contact to report. Should the crowd be solid? | **The owner's**, and it is a feel decision rather than a systems one: it changes how movement through a dense pocket reads. Charging `TUN-SUSPICION-GAIN-NPC-BUMP` for an overlap the player felt nothing from would be an impulse with no tell, which design law 3 forbids as firmly for a cost as for an ability | M4 |
