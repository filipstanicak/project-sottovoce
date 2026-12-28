---
id: ADR-0030
title: A jump at a wall takes hold of it, and a leap goes from hold to hold
version: 1.0.0
status: accepted
owner: Lead Game Designer
last_updated: 2026-12-29
depends_on: [ADR-0013, ADR-0028, ADR-0029, GDD-02-PLAYER, TDD-06-PAWN]
supersedes: none
---

# ADR-0030 — A jump at a wall takes hold of it, and a leap goes from hold to hold

- **Status:** accepted, and built in the Unreal core and pawn. **The owner has not leapt with it yet.**
- **Date:** 2026-12-29
- **Deciders:** owner, decision 23, from the controls: *"…was mir auffällt ist das ich nicht gegen eine
  Wand springen kann und er an eine Kante greift … Auch das zwischen Fenstern z.B. die Figur weiter an
  der Wand klettert, statt rüber zu springen."*
- **Amends:** ADR-0029 points 2 to 4 and 6; GDD-02 §7.3.1. The Unreal build only.

## Context

ADR-0029 gave the walls their holds. Three things about it were wrong at the controls:

- A press took a hold only within `TUN-TRAVERSE-PROBE-LENGTH` 0.9 m of the wall. A step earlier it was a
  hop into the wall and down again, though the wall had an edge.
- Hand over hand reaches 1.2 m, and the bare wall between two windows is mostly 1.0 to 2.5 m wide. A
  short gap was glided over at climbing pace with nothing in the hands. A longer one was a dead end.
- The way up to the first hold was a lift of 2.8 m/s and no jump.

The reference was looked at again, its published move list and a movement guide frame by frame. It runs
up a wall and grabs; hanging, one button with a direction leaps up, to either side, or with none
backwards off the wall; an upward leap that finds nothing comes back to the hold it left; and an empty
hand kept out in a fall closes on whatever goes by. It wins (ADR-0013).

## Options considered

| Option | Pros | Cons | Verdict |
|---|---|---|---|
| **A. Lengthen the arms**: larger `TUN-TRAVERSE-HOLD-*` | No new rule | The figure glides over still more bare wall, which is the complaint | Rejected |
| **B. Leaps on their own**, whenever the stick points at something further off | One button less to know | The stick alone would fling a player off a sill they were edging along, and the reference asks for the button | Taken for what an arm nearly reaches, rejected beyond it |
| **C. The reference's: the stick and the button** | Deliberate, learnable, and the way it goes is known | One more thing to learn | **Chosen** |

## Decision

1. **From the ground the way to a hold is a jump**, with a step on the wall. How high it goes is still
   `TUN-TRAVERSE-HOLD-FIRST` and `-RUNNING`, counted from the ground wherever in a hop the wall is met.
2. **A hop that comes to a wall takes hold without a second press**, if the stick points at the wall.
   So does the button kept down at a run.
3. **Hanging, a press leaps the way the stick points.** Up: the highest hold within
   `TUN-TRAVERSE-LEAP-UP`, or back to the same one. Aside: the next one within
   `TUN-TRAVERSE-LEAP-ASIDE`, or off the wall that way. Stick at rest: backwards off the wall. Pulled
   back it lets go, as before.
4. **Bare wall is never glided over.** What hand over hand allows and an arm does not span is a leap.
5. **A leap is a throw.** Gravity says how long it takes, its end is known when the feet leave, and it
   cannot be steered or broken off. Off the wall the body goes at `TUN-SPEED-RUN`, launched as a gap jump is.
6. **The button kept down in a fall catches** any hold that goes by, but not the one just let go, and not
   on the way across a gap between roofs, whose far side it would catch at.

## Consequences

### Positive
- At 377 of 504 sampled places where the arms can go no further along, a leap can. Before, all were dead ends.
- A climb is something one gets better at: a press just before the catch is the next leap.
- The prey gets a way off a wall that a hunter below cannot cut off, by one more route (law 5).

### Negative — stated honestly
- **Up a wall by leaps is faster than climbing it**, and nothing charges for that yet: the Unreal build has
  no suspicion. Law 1 says it must cost. Recommended is what running costs,
  `TUN-SUSPICION-GAIN-RUN`, from the leap to the catch. It is owner decision 23's open half.
- **A press with the stick at rest now leaves the wall**, where it used to do nothing. Whoever presses
  to be safe, falls.
- Not built: pushing off in the middle of the step up the wall, which the reference allows, and swinging
  round a corner on a lamp.
- The feet are still not placed on what is under them.

### Neutral / follow-on work required
- For each step of a hanging pawn eight searches run over the 2 273 holds instead of four. For one pawn it
  is nothing; for a server it is one more reason for the grid ADR-0029 asks for.

## Compliance

- `unreal/Tests/test_leaps.cpp` holds each rule above on a street made for it, and flies 62 leaps in the
  district itself: each ends hanging, none goes through a wall.
- Invariant 39 (TUNABLES §17): a leap reaches further than an arm.

## Revisit trigger

The owner, or any playtester, leaves a wall without meaning to more than now and then; or roofs are
reached so fast that hunting from them beats walking.
