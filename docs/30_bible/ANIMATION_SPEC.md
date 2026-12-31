---
id: BIBLE-ANIMATION-SPEC
title: Animation Specification
version: 0.2.0
status: draft
owner: Technical Director
last_updated: 2026-12-28
depends_on: [GDD-02-PLAYER, GDD-03-SOCIAL-STEALTH, TDD-06-PAWN, TDD-08-CROWD]
---

# Animation Specification

> **Context restated.** Project Sottovoce's core promise is that a player at blend-walk is
> indistinguishable from the 8–12 **clones** of their persona walking the same streets. That
> promise is delivered almost entirely by animation. The suspicion system, the crowd density,
> the render-state rule and the Compass's imprecision all exist to *support* it — and any one of
> them can be perfect while a single extra animation quietly destroys it.
>
> **The law this document exists to enforce:**
>
> > **Any animation a player can perform while Anonymous that their clones cannot is an
> > anonymity leak, and is a release blocker.**

> **HOW THIS DOCUMENT IS BUILT, SINCE 2026-11-16 (ADR-0026, US-0109).** It was written for two
> rigs and about 195 clips. **There is one rig and no clip.** Every figure — the local player,
> every other player, every civilian — is the same procedural skeleton, posed each frame by
> arithmetic from three things: how its body is moving, where it is standing, and what it is
> doing. §12 says what each part of this document became. **§1's boundary is unchanged and is
> still the law**; what changed is that §7's four layers have nothing left to compare.

---

## 1. The clone-parity boundary

The boundary is precise, and it is **not** "clones must do everything players do".

> **Parity is required for every animation reachable while Anonymous, and for nothing else.**

| Reachable while Anonymous | Parity required? | Why |
|---|---|---|
| Idle + all idle variations | **Yes, identical** | The state a player spends most of their life in |
| Blend-walk | **Yes, identical** | The safest movement in the game |
| Stroll | **Yes, identical** | The travel speed |
| Turn in place | **Yes, identical** | Happens constantly while scanning |
| All four blend-action idles | **Yes, identical** | These *are* clone behaviours; the player is imitating them |
| Run, sprint | No | Already Noticed — anonymity is spent |
| Climb, vault, mantle, drop | No | Same |
| Kill, stun, ability casts | No | Explicitly non-civilian; the tell is the point |
| Death, respawn | No | |

**The boundary is exactly the suspicion cliff at `TUN-SPEED-STROLL` 2.2 m/s.** Anything free is
imitated; anything that costs is exposed. That correspondence is not a coincidence — it is the
same design fact expressed in two systems.

### 1.1 Why this is the most dangerous constraint in the project

Every other rule in the corpus fails *loudly*. This one fails **silently**:

> A designer adds a charming idle variation — the Vetraio wipes their hands on their apron. It
> ships. It is only on the player rig, because that is where the animator was working. Nothing
> breaks. No test fails. The crowd count is still 78. Suspicion still works.
>
> Three weeks later, skilled playtesters are picking humans out of crowds reliably and cannot
> articulate why. The design looks broken. The balance model looks wrong. The actual cause is
> one 40-frame clip.

That is why enforcement is automated (§6) rather than left to review — human review will miss
it, every time.

---

## 2. The parity set

`PersonaData.anonymous_clip_names` declares this list. Every entry must exist, identically
named, in both the player rig's `AnimationLibrary` and the clone's.

**14 clips per persona.**

| # | Clip ID | Duration | Loop | Notes |
|---|---|---|---|---|
| 1 | `ANIM-IDLE-BASE` | 3.2 s | ✅ | The default standing loop |
| 2 | `ANIM-IDLE-VAR-A` | 4.1 s | ✅ | Weight shift |
| 3 | `ANIM-IDLE-VAR-B` | 5.4 s | ✅ | Look around — **the one players most want to add to and must not** |
| 4 | `ANIM-IDLE-VAR-C` | 3.8 s | ✅ | Persona-specific gesture (see §2.1) |
| 5 | `ANIM-TURN-L` | 0.7 s | ❌ | In-place turn, > 45° |
| 6 | `ANIM-TURN-R` | 0.7 s | ❌ | |
| 7 | `ANIM-BLENDWALK-LOOP` | 1.15 s | ✅ | **Stride cycle. Must match NPC stroll exactly** |
| 8 | `ANIM-BLENDWALK-START` | 0.35 s | ❌ | |
| 9 | `ANIM-BLENDWALK-STOP` | 0.40 s | ❌ | |
| 10 | `ANIM-STROLL-LOOP` | 0.78 s | ✅ | |
| 11 | `ANIM-BLEND-SIT` | 2.6 s | ✅ | Bench blend action |
| 12 | `ANIM-BLEND-LEAN` | 3.1 s | ✅ | Stall-counter blend action |
| 13 | `ANIM-BLEND-STAND` | 3.4 s | ✅ | Crowd-pocket blend action |
| 14 | `ANIM-BLEND-GROUP` | 1.15 s | ✅ | Walking-group formation walk. **Shares timing with `ANIM-BLENDWALK-LOOP`** |

### 2.1 Per-persona gesture (`ANIM-IDLE-VAR-C`)

Each persona has **one** distinctive idle gesture, and it exists on the clone rig too:

| Persona | Gesture |
|---|---|
| Vetraio | Inspects a pane held to the light |
| Cantatrice | Adjusts a sleeve, hums |
| Lucerna | Trims a wick |
| Pesatore | Checks a ledger |
| Cerusico *(Unreal)* | Holds a phial to the light and shakes it |
| Giullare *(Unreal)* | Juggles three balls that are not there, and bows |

**This is the only place persona-specific animation is permitted inside the parity set**, and it
is permitted precisely because the clones have it. It is also what makes crowd pockets read as a
market rather than a queue.

### 2.2 The stride-cycle constraint

`ANIM-BLENDWALK-LOOP` is **1.15 s**, and this number is load-bearing in two directions:

| Depends on it | Why |
|---|---|
| `TUN-SPEED-BLENDWALK` = `TUN-CROWD-NPC-SPEED-STROLL` = 1.4 m/s | TUNABLES invariant §17.1. If the *speeds* match but the *stride cycles* differ, a player is identifiable by gait — foot-plant timing is extremely visible in peripheral vision |
| `TUN-COMPASS-LOCK-FILL-TIME` 1.6 s | Deliberately **longer** than one stride cycle, so a lock cannot complete through the incidental gaps in a walking group ([`../10_gdd/03_social_stealth.md`](../10_gdd/03_social_stealth.md) §8.4) |

Changing the stride cycle therefore changes the Compass lock's behaviour. It is a tunable-class
number living in an animation, which is unusual and worth flagging in the clip's metadata.

---

## 3. The full animation list

Beyond the parity set. These are player-only and need no clone equivalent.

### 3.1 Locomotion

| Clip | Duration | Loop | State | Root motion |
|---|---|---|---|---|
| `ANIM-RUN-LOOP` | 0.54 s | ✅ | Run | ❌ |
| `ANIM-SPRINT-LOOP` | 0.44 s | ✅ | Sprint | ❌ |
| `ANIM-BACKPEDAL-LOOP` | 0.95 s | ✅ | any, moving backward | ❌ |

### 3.2 Traversal

| Clip | Duration | Loop | Matches tunable | Root motion |
|---|---|---|---|---|
| `ANIM-VAULT` | **0.55 s** | ❌ | `TUN-TRAVERSE-VAULT-DURATION` | ✅ |
| `ANIM-MANTLE` | **0.95 s** | ❌ | `TUN-TRAVERSE-MANTLE-DURATION` | ✅ |
| `ANIM-CLIMB-LOOP` | 1.0 s | ✅ | speed from `TUN-SPEED-CLIMB` | ❌ |
| `ANIM-CLIMB-MOUNT` | 0.5 s | ❌ | | ✅ |
| `ANIM-CLIMB-TOP` | 0.8 s | ❌ | | ✅ |
| `ANIM-DROP-FALL` | — | ✅ | | ❌ |
| `ANIM-DROP-LAND-SOFT` | 0.35 s | ❌ | ≤ `TUN-TRAVERSE-DROP-SAFE-HEIGHT` | ❌ |
| `ANIM-DROP-LAND-HARD` | **0.80 s** | ❌ | `TUN-TRAVERSE-DROP-STAGGER` | ❌ |
| `ANIM-LEDGE-GRAB` | 0.4 s | ❌ | | ✅ |

### 3.3 Combat and abilities

| Clip | Duration | Matches tunable | Notes |
|---|---|---|---|
| `ANIM-KILL` | **1.40 s** | `TUN-KILL-ANIM-DURATION` | **Contact frame at 0.90 s** = `TUN-KILL-CORPSE-SPAWN-DELAY`. See §4.1 |
| `ANIM-KILL-VICTIM` | 1.40 s | | Victim's paired reaction |
| `ANIM-KILL-WHIFF` | 0.7 s | | **Must exist.** A rejected kill is never silence |
| `ANIM-STUN-DELIVER` | **0.70 s** | `TUN-STUN-ANIM-DURATION` | |
| `ANIM-STUN-RECEIVE` | **4.00 s** | `TUN-STUN-FREEZE` | Held, then recovery |
| `ANIM-STUN-INVALID` | **2.00 s** | `TUN-STUN-INVALID-STAGGER` | Deliberately graceless — flailing should look like flailing |
| `ANIM-CONTEST-LOSE` | **1.50 s** | `TUN-KILL-CONTEST-STAGGER` | **ADDED 2026-09-01 (ADR-0017).** The third stagger, and the one this table was missing: `ANIM-STUN-INVALID` and `ANIM-LUNGE-WHIFF` were both already here against their own tunables, and the contest loser had nothing to play. Found by giving all three a shared home — `Staggered` — rather than by reading the table. **Derived like its two siblings**, so no duration was invented. Read as *beaten to it* rather than as flailing: the loser committed correctly and was second |
| `ANIM-CINDERFALL-THROW` | **0.45 s** | `TUN-CINDERFALL-CAST-TIME` | |
| `ANIM-WHISPERBOLT-WINDUP` | **1.00 s** | `TUN-WHISPERBOLT-WINDUP` | **The most important tell in the game.** Static, unmistakable throwing pose |
| `ANIM-WHISPERBOLT-RELEASE` | 0.3 s | | |
| `ANIM-SECONDFACE-MORPH-IN` | **0.80 s** | `TUN-SECONDFACE-CAST-TIME` | |
| `ANIM-SECONDFACE-MORPH-OUT` | **0.60 s** | `TUN-SECONDFACE-BREAK-TELL-DURATION` | Fires at a moment the player did not choose — **the more important of the two** |
| `ANIM-LUNGE-WINDUP` | **0.25 s** | `TUN-LUNGE-WINDUP` | |
| `ANIM-LUNGE-DASH` | 0.67 s | derived | |
| `ANIM-LUNGE-WHIFF` | **1.20 s** | `TUN-LUNGE-WHIFF-STAGGER` | |
| `ANIM-DEATH` | 1.2 s | | Into the corpse pose |
| `ANIM-BUMP-REACT` | 0.4 s | | **NPC clip.** The visible tell of an NPC bump |
| `ANIM-STARTLE-FLEE` | 0.5 s | | **NPC clip** |
| `ANIM-GAWK` | 4.0 s | | **NPC clip**, looping |

**Bold durations are driven by a tunable and must match it.** `test_anim_durations_match_tunables.gd` *(no such file)*
asserts every one, because an animation that outlasts its tunable produces a window where the
player is visually committed but mechanically free — which reads as the game being unresponsive.

---

## 4. Root-motion policy

> **Root motion is used for traversal only. Never for locomotion, never for combat.**

| Category | Root motion | Reason |
|---|---|---|
| Locomotion (walk, stroll, run, sprint) | **❌ Never** | Speed comes from `MovementTuning`, and prediction replays that integration. Root motion would make the *animation* authoritative over position, which would diverge between server and client |
| Traversal (vault, mantle, climb mount/top, ledge grab) | **✅ Yes, for placement** | These are fixed-displacement manoeuvres against static geometry. Root motion gives exact foot and hand placement *within* a displacement the simulation decides — see §4.2 |
| Combat (kill, stun, abilities) | **❌ Never** | The killer must remain exactly where the server says. A kill animation that moved the killer would need lag-compensated reconciliation of the animation itself |
| Death | ❌ | Corpse position is server-authoritative |

### 4.0 Which layer owns position — clarified in US-0019

"The displacement is identical on every peer because the geometry is" is true of the geometry
and not automatically of the *clip*. An animation advanced by frame time, on a client that is
interpolating, is not the same source of truth as one advanced by tick count on a headless
server — and pawn position is replayed during reconciliation, where anything frame-driven
diverges (TDD-03 §3.1).

**So the simulation owns position and the animation is matched to it.**
`TraversalResolver.plan()` commits a start, a target and an arc peak once, at the instant of the
press, from that tick's probe reading; the traversal state interpolates them by tick. Root
motion aligns hands and feet *within* that displacement rather than deciding it.

This does not relax §4's table. Root motion still appears on traversal clips and nowhere else,
for exactly the reason given: those manoeuvres are fixed displacements against static geometry.
It says which layer is authoritative when the two disagree, which the table did not.

### 4.1 The kill animation's contact frame

*The Godot build. In the Unreal build a kill is a scene of 2.6 s with its contact at 1.1 s: §12.4, ADR-0036.*

`ANIM-KILL` is 1.40 s with its **contact frame at 0.90 s**. That is not an art decision — it is
`TUN-KILL-CORPSE-SPAWN-DELAY`, and three systems read it:

| System | Uses it for |
|---|---|
| `SYS-KILL` | When the victim actually dies and the corpse spawns |
| `SYS-PAWN` | `KillAnim.is_interruptible()` returns false **after** this frame — a last-second stun is a genuine save before it and cosmetic after |
| `SYS-CROWD` | When the Startle wave and Gawk tokens fire |

**If the animator moves the contact frame, gameplay changes.** The clip's metadata must carry a
comment saying so, and `test_anim_durations_match_tunables.gd` *(no such file)* covers it.

---

## 5. The state machine graph

Mirrors the pawn state machine ([`../10_gdd/02_player_controller.md`](../10_gdd/02_player_controller.md) §3)
but is **driven by it**, never the reverse. The `AnimationTree` reads `PawnContext.state_id`; it
never decides a state.

```mermaid
stateDiagram-v2
    direction LR
    state "Locomotion (BlendSpace1D on speed)" as Loco {
        [*] --> IdleSet
        IdleSet --> BlendWalk: speed > 0.1
        BlendWalk --> Stroll: speed > 1.7
        Stroll --> Run: speed > 2.8
        Run --> Sprint: speed > 5.4
        Sprint --> Run: speed < 5.4
        BlendWalk --> IdleSet: speed < 0.1
    }
    state "Idle variation cycler" as IdleSet {
        [*] --> IdleBase
        IdleBase --> IdleVarA: timer, weighted random
        IdleBase --> IdleVarB: timer
        IdleBase --> IdleVarC: timer
        IdleVarA --> IdleBase
        IdleVarB --> IdleBase
        IdleVarC --> IdleBase
    }

    Loco --> Traversal: state_id in {Vault, Climb, Drop}
    Traversal --> Loco: clip end
    Loco --> Blended: state_id == Blended
    Blended --> Loco: state_id changed
    Loco --> Combat: state_id in {KillAnim, StunAnim, Stunned}
    Loco --> Recovery: state_id == Staggered
    Recovery --> Loco: state timer
    Combat --> Loco: clip end
    Loco --> Dead: state_id == Dead
    Dead --> [*]
```

**`Recovery` IS SEPARATE FROM `Combat` BECAUSE ITS EXIT IS A TIMER, NOT A CLIP END.**
`Staggered` (ADR-0017) lasts `PawnContext.stagger_ticks` — 1.5 s, 2.0 s or 1.2 s depending
on which of the three rules entered it — so one node with one clip length cannot serve it,
and the three clips above are different lengths on purpose. Folding it into `Combat` would
make the graph claim an exit condition the state does not have.

**AND ITS CLIP MUST NOT READ AS `ANIM-STUN-RECEIVE`.** `Stunned` is done to you by another
player and `Staggered` is done to you by your own failed action; a spectator who cannot tell
them apart cannot tell whether the prey earned it. The three recovery clips are graceless in
three different ways, and that is the distinction rather than a flourish.

### 5.1 The idle cycler runs identically on clones

The weighted-random idle variation cycler is **the same node graph with the same weights** on the
player rig and the clone rig, seeded per-instance. If players cycled variations on a different
schedule from clones — even with the same clips — the *rhythm* would be a discriminator.

This is the subtlest form of the parity failure and the one most likely to be introduced by
someone "improving" the player's idle feel.

---

## 6. Blend times

| Transition | Blend | Reason |
|---|---|---|
| Within locomotion (`BlendSpace1D`) | continuous | Speed-driven |
| Idle ↔ blend-walk | 0.18 s | |
| Locomotion → traversal | 0.10 s | Snappy — traversal must feel immediate |
| Traversal → locomotion | 0.15 s | |
| Locomotion → combat | **0.05 s** | Near-instant. The kill and stun tells must not be softened by a blend |
| Combat → locomotion | 0.20 s | |
| Any → `Blended` | 0.35 s | = `TUN-BLEND-ENTRY-TIME`; the transition is visibly a commitment |
| `Blended` → any | 0.30 s | = `TUN-BLEND-EXIT-TIME` |
| Any → death | 0.08 s | |

**Combat transitions are 0.05 s deliberately.** `TUN-FEEL-INPUT-TO-ANIM-MAX` is 80 ms total, and
a generous blend would consume most of it. The tell must start on the frame the ability does.

---

## 7. The clone-parity enforcement mechanism

Four independent layers. Four, because a single check gets deleted eventually by someone who does
not know why it exists.

| # | Layer | Catches | Where |
|---|---|---|---|
| 1 | **Data** — `PersonaData.anonymous_clip_names` | Authoring drift | `data/personas/*.tres` |
| 2 | **Test** — `test_clone_animation_parity.gd` | A player animation with no clone equivalent | CI, every push |
| 3 | **Runtime assert (debug)** — on entering an Anonymous-reachable state, assert the clip played is in the parity set | A state playing an off-list clip | Debug builds |
| 4 | **Director** — `TUN-CROWD-CLONE-LOCAL-MIN` 2 clones of each in-use persona within 25 m | **Local depletion** — global sufficiency with a local hole | `CrowdDirector` |

### 7.1 The parity table

Generated from `PersonaData` and asserted by layer 2. This is the artefact an animator checks
against.

| Player clip | Clone clip | Vetraio | Cantatrice | Lucerna | Pesatore |
|---|---|---|---|---|---|
| `ANIM-IDLE-BASE` | same | ✅ | ✅ | ✅ | ✅ |
| `ANIM-IDLE-VAR-A` | same | ✅ | ✅ | ✅ | ✅ |
| `ANIM-IDLE-VAR-B` | same | ✅ | ✅ | ✅ | ✅ |
| `ANIM-IDLE-VAR-C` | same | ✅ | ✅ | ✅ | ✅ |
| `ANIM-TURN-L` / `-R` | same | ✅ | ✅ | ✅ | ✅ |
| `ANIM-BLENDWALK-LOOP` | same | ✅ | ✅ | ✅ | ✅ |
| `ANIM-BLENDWALK-START` / `-STOP` | same | ✅ | ✅ | ✅ | ✅ |
| `ANIM-STROLL-LOOP` | same | ✅ | ✅ | ✅ | ✅ |
| `ANIM-BLEND-SIT` | same | ✅ | ✅ | ✅ | ✅ |
| `ANIM-BLEND-LEAN` | same | ✅ | ✅ | ✅ | ✅ |
| `ANIM-BLEND-STAND` | same | ✅ | ✅ | ✅ | ✅ |
| `ANIM-BLEND-GROUP` | same | ✅ | ✅ | ✅ | ✅ |
| *(everything in §3)* | **none required** | — | — | — | — |

### 7.2 Adding an animation — the checklist

- [ ] Is it reachable while **Anonymous**? If yes, **it must be authored on the clone rig in the
      same commit**, and added to `anonymous_clip_names`.
- [ ] If its duration is driven by a `TUN-` value, does it match exactly?
- [ ] Does it need root motion? (Traversal only — §4.)
- [ ] Does it have a blend time in §6?
- [ ] Does it change a contact frame any system reads? (§4.1)
- [ ] Run `test_clone_animation_parity.gd` and `test_anim_durations_match_tunables.gd` *(no such file)*.

---

## 8. MVP scope

Deliberately bounded, and the bound falls out of §1 rather than from a budget:

| Set | Clips | × personas | Total |
|---|---|---|---|
| Parity set (§2) | 14 | 4 | **56** |
| Locomotion (§3.1) | 4 | 4 | 16 |
| Traversal (§3.2) | 9 | 4 | 36 |
| Combat + abilities (§3.3, player) | 15 | 4 | 60 |
| NPC-only (bump, startle, gawk) | 3 | 9 archetypes | 27 |
| **Total** | | | **~195 clips** |

**The parity set is the expensive half in practice**, because those 56 clips must exist twice
(player rig and clone rig) and must match. That is the real cost of the anonymity promise, and it
is worth knowing before anyone proposes a fifth persona: **+14 clips × 2 rigs, minimum.**

MVP quality bar (per `SCOPE_FENCE` §5): blends may pop, timing may be rough. **Clone parity may
not be rough** — it is the one animation property with no acceptable MVP-quality degradation.

---

## 12. The procedural rig (ADR-0026, US-0109)

*Numbered 12 and placed here so §10 and §11 keep their numbers.*

`scripts/presentation/pawn_visuals/`. A figure is a `FigureRig` — pelvis, trunk, head, two arms
and two legs of two bones each — in a `FigureShape`'s proportions, and `FigureAnimator` poses it
sixty times a second.

### 12.1 What the pose is read from

| Read from | Gives | The same for a player and a clone because |
|---|---|---|
| **How the body moved** since the last frame | Standing or stepping; the stride's reach and speed; a run's lean | It is measured off the body's own position, not told |
| **Where it is standing** (`FigurePlaces`) | Seated on a bench; leaning on a counter | The place decides, never the occupant: a client is not told another player's blend, so nothing else could |
| **What it is doing** (`FigureDirector`) | Climbing, striking, shoving, reeling, choking, dead, lunging; a civilian's flinch and stare | Every one is past §1's boundary |

**No state reachable while Anonymous is told to a figure.** Idle, blend-walk, stroll, and all four
blend-action idles are read from movement and place. `test_figure_director.gd` holds the line:
every pawn state is either walked or acted, and none that a civilian could be mistaken for is an
act.

### 12.2 What each part of this document became

| Section | Was | Is |
|---|---|---|
| §2, the parity set | 14 clips on each of two rigs | Poses of one rig. The stride cycles are §2's and §3.1's numbers: 1.15 s at `TUN-SPEED-BLENDWALK`, 0.78 s at stroll, 0.54 s at run, 0.44 s at sprint, interpolated between (`FigureMotion.cycle_seconds`) |
| §2.2, the stride constraint | A duration in a clip | The same number, in `FigureMotion`. **The stride follows the ground**: it advances by distance covered, so feet do not slide |
| §2.1, the per-persona gesture | `ANIM-IDLE-VAR-C` | **Not built.** What a persona carries is held instead — the Lucerna's pole arm and the Pesatore's ledger arm do not swing, on player and clone alike |
| §5.1, the idle cycler | A graph on each rig | One function; each figure's offset into it is the next step of one sequence, so no two stand in step and the offset says nothing of who it is |
| §4, root motion | On traversal clips | **None.** The pawn moves the figure; a traversal is a held pose |
| §6, blend times | Per transition | One easing toward the wanted pose, for everything |
| §7, enforcement | Four layers comparing two libraries | `test_the_clone_moves_as_the_player_does.gd`: one figure built as another player's pawn is and one as `NpcView` builds a civilian, walked down the same line and sat on the same bench, joint for joint. And nothing that poses a figure names a player, a slot or a persona |

### 12.3 What it is not

A pose rather than a performance. No turn-in-place, no start and stop steps, no whiff, no contact
frame authored into a strike, no animation LOD (US-0045) — and nothing that a captured clip gives
that arithmetic does not: weight, anticipation, a hand that actually closes on a ledge. **§1 has
no MVP-quality degradation and has not been given one**; everything else here is what §8 calls
rough.

### 12.4 In the Unreal build (ADR-0028)

Clips on a skeleton, chosen from the same two sources: how the body moved, and what it is doing.
`sv::figure::acting` answers the second for a way over, up or down: which act, and how far through
it. **The act is sampled by that part and never played by the clock**, so a hand is on the ledge when
the body is, whatever the wall's height. A climb is counted from the top, one reach every 0.90 m, so
its last reach always meets the pull-up. It is for drawing only: no rule reads it.

**Hand over hand (ADR-0029)** the clip gives the body and the hold gives the hands. `Hang` is sampled for
the reach from one hold to the next, and `sv::figure::hands` says where each hand is and how firmly; the
arms are bent to it afterwards by two-bone IK. The clip is made to the lengths in `sv/holds.h`, so the
bend is small. The feet push against the wall and are not placed: a foot may stand on nothing.

**Through the air (ADR-0030)** there are `LeapUp`, `LeapLeft`, `LeapRight` and `WallRun`, sampled by how
much of the flight is over. Each begins and ends in the hanging pose. Both hands let go in the first
eighth of it and close one after the other in its last third. A foot set on the wall in `WallRun` goes
down as the body goes up, so it stays where it was set. Off the wall the figure turns at 12 rad/s: the
rule turns it at once, which is drawn as a turn and not as a jump.

**On the ground (ADR-0031)** walk, stroll, run and sprint share one phase, and it goes by the ground covered
over the stride each of them measures. Loops are whole frames at 60 a second, or each round begins with a
jerk. A change of clip is not a blend: the new one plays at once, and the difference to the old pose dies away
with its own momentum (`FSvEase`). Standing feet are planted in the world, each at its own height, and step
under the body when it has turned or moved (`FSvFeet`). Whoever turns about goes through no standing pose:
it stands only after 0.09 s of not moving. The stroll is one recorded man halfway to his own mirror image,
because a loop of somebody who limps limps for ever: his feet lifted 31 cm and 14 cm, and now 25 and 25.

**A body has weight (`FSvSway`).** The rules start and stop a pawn within about a tenth of a second and that
stays: what is asked for happens at once, and what is drawn is a body to which it happens. Three speeds are kept: that of
the feet, a trunk that comes after them and comes to rest without going past, and arms that come after the trunk
and swing a little past. Their difference is the lean: ahead into a start, back against a stop, towards
the new way when it turns about, into every curve. The trunk is thrown on when the feet stop, the arms swing
once more, the knees give up to 6 cm, and three quarters of it is taken back at the neck, so the head stays
level. At an even pace straight ahead nothing of it is left, and it is read from movement alone, for everybody.

**A run is built from what is measured on people** (`running.py` with the figures' sources), one joint after
another, and no longer an animator's from the hips up: his trunk went 29 degrees from side to side, his shoulders
turned 84 and his hips 1. From end to end of a round, for a run at 4.5 m/s and a sprint at 6.2:

| | Run | Sprint | Measured on people |
|---|---|---|---|
| Trunk ahead | 26° | 30° | 7° ± 4° at 3.4 m/s, more when faster. **Ours is the reference's and no runner's**: 25° to 28° from hip to neck at a run, measured in the reference itself on 2026-12-30. It was 15° and 19° |
| Trunk from side to side | 4° | 4° | 6° to 7° in a recorded jog |
| Shoulders turn | 31° | 34° | 34° to 38° at 3.0 to 4.75 m/s |
| Hips turn, against them | 17° | 19° | 16° to 19° |
| A foot stands | 0.17 s | 0.12 s | 0.17 to 0.18 s near 4.5 m/s |
| The hips rise and fall | 6 cm | 5 cm | 10 cm at a slower beat; ours follows from the flight and the fall of it |

The whole line from the ankle leans, hips and all; the head stays upright and looks ahead. **Walks do not waddle**
(`captured.steadier`, `captured.narrower`): the trunk goes 2.4° from side to side, the hips turn 9° at most and go 4.3 cm
aside, which is what people do at 1.4 m/s; a slow recording played faster had kept the 6 to 7 cm of slow walkers.
Who walks with a stick keeps his sway. The lean into a curve comes to rest without going past.

**A foot that is down stays down**, in a walk as in a stand: from where the clip begins to carry with it until
the clip lifts it, or until the body is 16 cm from where it should be. Out of standing the foot left behind goes
first, else the one on the side it turns to. And **every walk swings its
arms against its legs**: one recording did it a quarter of a round late, and any blend with it was a jolt.

**Nobody stops dead** (`FSvHeft`). The rules have a sprinter standing after 0.26 s, and that stays so. The figure
is drawn 0.11 s after the place the rules have it at, which makes 0.36 s of the same stop, and a turn about goes
through standing instead of bouncing. Slower than a walk **the steps get shorter and not slower**: the walk is
laid over standing by how slow it is. Whoever climbs, strikes or falls closes up within 0.3 s. A kill and a stun are judged
where the rules have somebody, which at a run is half a metre ahead of where one sees them.

**A runner who is stopped throws a foot ahead** (`FSvBrake`, the clips `BrakeL` and `BrakeR`). The reference does it
so, measured: within 0.1 s a wide step, side on, the other arm out, upright after 0.4 s and still after 0.6 s. It
begins when somebody who ran at 3 m/s or more loses 7 m/s in a second and has less than half a metre to go; from a
sprint that is one stride later. Where the foot comes down follows from the pace (`FSvBrake::Left`), so it lands
where the body will come to a stand and is not dragged along; it is the foot that was in the air. A turn about at a run begins the same
way and goes on into the new way. The step is as hard on the head as setting off at a run is, and no harder.

**Whoever turns about out of standing keeps his feet where they are** (`FSvPivot`) while the body comes round over
them, for as long as it still turns, at most 0.4 s and 30 cm; the reference takes 0.35 s. He bends into it by up to
15° and gives at the knees, and then the first stride lifts its foot clear of the ground, which it did not before.
None of this is known to a rule: a pawn is where it was, at the same tick, and civilians do the same.

**Whoever is hidden bows** (`FSvSway`, `Bowed`): the head by 19°, the trunk by 6°, the arms a little in, within half a
second, in standing and in walking. It is drawn for one's own figure on one's own screen and for nobody else, because a
clone never does it (law 2).

**A kill is a pair of clips (ADR-0036)**, `Slay…` for the one and `Slain…` for the other, made in one go and run in step, so
what the one does is what happens to the other. Both are sampled by how much of the scene is over. A hand that holds
is made to hold the other's joint and is placed on it again in the game (`FSvDuel`), because nobody is as tall as
the one it was made on. Blades are in the hand only while they are needed. Cloth sinks with the hips of whoever falls.
**A new persona needs its four before it can be played** (`SvClips.h` does not compile without them), and `-SvDuel=<folder>` shows them all.

**From above there are six more (`skyfalls.py`, ADR-0039)**, one for each persona. The clip begins in the air and has its feet on the other's
chest at 0.75 s (`sv::duel::kLands`); the way through the air is the rule's, and what of it is longer than that is drawn as a jump. Whoever is
struck looks up at 0.3 s, throws up the arms and is on the ground at 1.09 s. `quick.py` finds a jump or a limb that is too fast in
four seconds, without building a figure: run it before anything slower. **One's own figure is told its pose in every frame**
(`ASvPawn::Seem`): until 2026-12-31 it was thirty times a second, and every blow of one's own stuttered.

**On a bench there are seven more (`seated.py`, ADR-0040)**, six from before it and one from behind, and three clips for sitting itself: `SitDown` 1.0 s,
`Sits` round and round, `StandUp` 0.8 s. Each figure sits in its own way (`sit_sheet.py` shows all eleven). The seat is 0.45 m up and as deep, and whoever sits
has their feet 0.36 m before its edge: the rule puts them there, the clip knows of it. Skirts and coats follow the thighs well enough;
**the singer's gown does not**, it stands up before her like an umbrella, so it has a third shape, `Sits` (`tools/unreal/seated_cloth.py`, run it again after
her mesh is imported anew). The view of such a kill stays on the street's side, or those beside the struck one would sit in it.

**Everybody blinks** (`FSvFace`, ADR-0038): shut in 0.07 s and open again in 0.13, every 1.8 to 6 s, now and then twice. A brow
is knit over a blow, and the lids of whoever falls come down to three quarters. Player and civilian by the same rule.

**The eye** turns with the mouse in every drawn frame and never waits for a 60 Hz step. It sets off a moment
after the body and comes to rest a moment after it (`FSvTrail`); at an even pace nothing is left of that.

| | Speed | Round |
|---|---|---|
| Walk | 1.4 m/s | 1.05 s |
| Stroll | 2.2 m/s | 0.87 s |
| Run | 4.5 m/s | 0.62 s |
| Sprint | 6.2 m/s | 0.53 s |

A fall faster than 6.5 m/s flails, a round every 6 m. Out of the air the knees give by how fast it came down,
and at a run and faster than 8.5 m/s it goes over the shoulder. Both are drawn only: no rule waits for them.

**Joints bend as people's do.** A clip says where hands and feet are; how a limb is turned about its own length
nobody had said, so a thigh kept its turn while the knee folded to the side of it, by up to 72° too far, and an elbow
folded across its hinge. The bench's `hinges.py` now gives every moment of every clip that turn: a thigh and an upper
arm turn until knee and elbow fold as hinges do, a forearm carries most of what the hand is turned, and no part of an
arm goes round faster than 1 150° a second. A clip is measured with `human.py`, against ranges people have: elbow to
150°, wrist 82°, knee 150°, ankle 45° up and 58° down. Knees fold as hinges in all of the nine figures' 431 clips but two, which are a degree over. What is left beyond a range is
short, and most of it is a hip, a wrist or a fast arm in a leap, a roll or a fall.

**An ankle is no ball joint either.** Feet had stood turned and tilted against the shin further than one can bend them.
`hinges.py` holds every foot to 25° of turning and 26° to 34° of tilting, and evens out a thigh or a knee that jumped from one
picture to the next. In a kill an arm that is held stays outside the body it is held against: from up to 9 cm in it, to
6 at the most.

**A hip goes so far, and the small of the back does the rest.** A crouch had asked a thigh for up to 154° against the pelvis, and whoever
fell on his side had his legs crossed by up to 50°. Now the pelvis gives once a thigh is at 116° or 26° across, and the back takes the
same angle the other way, so the feet and the trunk stay where the clip has them (`moves.figure`, `pairs.Actor.stand`).

**A roll, a vault and a fall onto the back are our own** (`tumble.py`), and no longer a library's. The roll is hands, right shoulder, back, left hip,
feet, and the hips are as high as whatever is lowest lets them be. The vault is a runner's: one hand on the wall from a fifth to two thirds of
the way, both legs past it on the other side, the head hardly higher than before. Who is struck down has his head thrown back first, takes a step that
does not hold him, sits down, and only then lies.

**What is left** of 614 clips of eleven figures: 147 pass a range somewhere, mostly for one to three pictures and by a few degrees: an arm in a fall or
in a blow, a foot under somebody who tips over. Of the surgeon's 60 it is 9, from 22.

**Everybody stands and talks in their own way** (`airs.py`, ADR-0037): `Idle` is 10 s for the six and has one gesture of the trade in it, `Talk` 5 s. Players and
clones have the same clip and enter it at different moments.

**A foot comes down from above.** The clips' feet skimmed the last 20 cm of each step a centimetre over the ground.
`FSvFeet` holds a swinging foot up to 5 cm above the ground by how fast it goes, and it comes down as it slows; one that
closes a stand is over its place before it is down. The longest a foot now slides in a stop or a turn is 9 cm, from 27.

**Hands have fingers.** A hand was sculpted at one curl, most of a fist, and hung, ran, fell and held on like that. It
has four bones now: three for the four fingers, one after the other, and one for the thumb (`tools/unreal/finger_bones.py`
puts them into a mesh that is already in the game). No clip knows of them. `FSvFingers` reads from what the body does
how far they are bent: half open at rest, a loose fist at a run, hooked over a sill, flat on a wall, spread in a fall or
under a blow, shut round a blade, and never quite still. It is the same for everybody who does the same, so it tells
nobody apart. A hand made round something its owner always carries has no such bones and stays shut: both of the porter's
and the water carrier's, one of the lamplighter's and the fishwife's. A figure imported anew needs them again:
`.ci/add_unreal_fingers.sh`.

**Cloth lies down.** A skirt is stiff on its joints and stood open like a bowl round whoever lay on his back; the
glassmaker's apron stood up like a tent over every one of his deaths. A figure with a coat, a skirt or an apron has a
second shape, `Lies`, sunk onto its legs, which `USvFigure` blends in as the hips go down. The singer brought hers from
the bench; `tools/unreal/lying_cloth.py` makes the other six's, at all three distances. In the moment of the fall itself,
with the legs in the air, a long coat still stands open.

**Feet roll over the ball.** A foot was one piece from heel to toe and left the ground like a board. All eleven figures
have a bone for the toes now (`tools/unreal/toe_bones.py`, which reads where the ball is from the foot itself).
`FSvToes` keeps them flat on the ground while the heel is up already: by how steep the foot stands, how close its tip is
to the ground, and only while that tip hardly moves, or a low swing would bend it too. The ankle comes down by what the
bent foot is shorter. A walk bends them by some 35°, a kneeling foot by 38° at most.

**A forearm turns along its whole length.** What a palm is turned by lay at the elbow, 45° to 86° of it in 34 of the
glassmaker's clips, and wrung the sleeve there. Two more bones, `Fore` and `Mid` (`tools/unreal/forearm_bones.py`), take
all of it back at the elbow and half of it in the middle (`SvLimbs::ShareOut`).

**A back bends along its small.** A trunk folded within 5 to 8 cm of the hips and was a board above. `Loin`
(`tools/unreal/spine_bones.py`) holds the small of the back and takes half of the bend, handing over to the ribs halfway
up to the neck. Shoulders, neck and every place a hand reaches for stay where the clips put them.

**A raised arm takes its shoulder along.** `Cap0/1` (`tools/unreal/shoulder_bones.py`) hold the corner of the trunk round
each joint; it goes up by a quarter of an upper arm's length as the arm goes overhead. The joint itself stays, or a
straight arm on a sill would have to bend.

**A knee under a falling body goes inward before the ground makes it** (`left_knee`, `right_knee` in the bench's
`pairs.py`). Asked anew every moment which way was nearer, it changed sides in mid-fall and threw the leg round by up
to 57° in one frame, in four scenes.

---

## 10. Retired clips

Retired IDs are kept and never reused ([`NAMING_AND_IDS.md`](NAMING_AND_IDS.md) §2.3).

### ANIM-JOG-LOOP — DEPRECATED 2026-08-12, no successor

0.62 s, mirrored, no root motion. It animated the `Jog` speed rung, which US-0090 removed from
the ladder: `INPUT-RUN` resolves to Run now and there is nothing between stroll and run to
animate. No clip was ever authored, so nothing was thrown away — but the ID was merged, and a
merged ID outlives the thing it named.

---

## 11. Open questions

| # | Question | Position | Needed by |
|---|---|---|---|
| 1 | Should the four blend-action idles be persona-specific, or shared across personas? Shared quarters the cost (4 clips instead of 16) but makes a blending player's *pose* identical regardless of persona — which is fine, since clones would share it too. | **Shared for MVP.** Revisit only if it reads as robotic in a dense pocket | M3 |
| 2 | `ANIM-BLENDWALK-LOOP`'s 1.15 s stride cycle is a gameplay-relevant number living in an animation, and `TUN-COMPASS-LOCK-FILL-TIME` is tuned against it. Should it be a tunable that the animation is authored to match? | Yes in principle, but Godot has no clean way to retime a clip from a resource. For now: flag it in the clip metadata and cover it with a test | M3 |
| 3 | Does animation LOD ([`../20_tdd/08_crowd_system.md`](../20_tdd/08_crowd_system.md) §4.2) risk breaking parity at band boundaries — a Mid-band clone using a reduced blend tree while a Near-band player uses the full one? | **Real risk.** The mitigation is that LOD must never change silhouette or gait inside `TUN-COMPASS-RANGE-MAX`, asserted by `test_anim_lod_silhouette.gd` *(no such file)*. Worth re-measuring at M3 with real clips | M3 |
| 4 | Should players see their *own* character with the full idle-variation set, or a reduced one, given they are looking at their own back constantly? | Full set, identical. Any divergence between what you see of yourself and what others see of you is a bug factory | — |
