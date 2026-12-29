---
id: ADR-0031
title: A body turns to where it goes, and moves as fast as its legs
version: 1.0.0
status: accepted
owner: Lead Game Designer
last_updated: 2026-12-29
depends_on: [ADR-0013, ADR-0028, ADR-0029, GDD-02-PLAYER, BIBLE-ANIMATION-SPEC]
supersedes: none
---

# ADR-0031 — A body turns to where it goes, and moves as fast as its legs

- **Status:** accepted, and built in the Unreal core and pawn. **The owner has not walked with it yet.**
- **Date:** 2026-12-29
- **Deciders:** owner, decision 24: *"…vorallem das jede einzelne Animation sehr sauber und von der
  Geschwindigkeit her passend ist … Saubere Animationen sind das A und O."* The rule follows from it.
- **Amends:** GDD-02 §2, the frame the stick is read in; ANIMATION_SPEC §12.4. The Unreal build only.

## Context

The pawn faced its camera and strafed. Two things are wrong with that:

- **It gives a player away.** No civilian ever goes sideways or backwards. A figure that does is a human,
  readable across a square, and the player pays for it without having done anything (laws 1 and 2).
- **It cannot be animated cleanly** with a walk that goes forwards: the feet slid over the ground on every
  way but one.

In the reference the camera is free and the figure turns to where it goes. It wins (ADR-0013). The gaits were
measured in two recordings of it: a walking round takes 0.90 to 1.03 s, a running one 0.52 to 0.57 s.

## Options considered

| Option | Pros | Cons | Verdict |
|---|---|---|---|
| **A. Clips for eight directions** | The rule stays | Strafing still says *human*; eight times the clips | Rejected |
| **B. Turn only the drawn body** | No rule changes | What others see and what the kill cone reads would be two directions | Rejected |
| **C. The body turns, as the reference's does** | No sliding, no giveaway | A cone read from the body is no longer aimed by the mouse alone | **Chosen** |

## Decision

1. **The body turns towards the stick** at `TUN-SPEED-TURN-RATE-GROUND`. Standing, it keeps its facing while
   its player looks round. `TUN-SPEED-BACKPEDAL-MULT` prices nothing in this build: nobody goes backwards.
2. **A press of the traverse button turns it at once**, towards the stick, or towards the view if the stick
   rests. A way over or up must not wait for a body to come round.
3. **On a way it faces along it, on a wall the wall, led by a group its own travel.**
4. **Legs go by the ground covered**, never by the clock: one phase for all gaits, from what each stride
   measures. Standing feet stay where they were put, and step when the body has left them behind.
5. **Going along a wall takes `TUN-TRAVERSE-HOLD-ASIDE-SPEED`**, not the speed of climbing.
6. **The drawn body may lean, dip and look ahead by its own motion only.** Never by its player's camera: a
   head that turns where a player looks tells everybody who is one.

## Consequences

### Positive
- Measured on the ground the standing foot now moves at 0.05 m/s in a walk, 0.2 in a run and 0.3 in a
  sprint, where it moved at up to 4. Since a foot that is down is held (`FSvFeet::Walk`) it does not move at
  all in an even walk or run.
- A player who walks looks like a civilian from every side.

### Negative — stated honestly
- **The kill and stun cones are open.** They read the body's facing, which the mouse no longer sets. No kill
  exists in this build yet. Recommended: judge both from the look, as the reference does.
- The walk was 1.17 s a round at 1.4 m/s against the reference's 0.9 to 1.0; since 2026-12-29 it is 1.05 by
  a shorter stride. Its walkers go faster still. The speed is a tunable the balance rests on, and is left alone.
- The walks come from a recorded library, the run is built from measurements of runners. They are not the reference's own.

## Compliance

- `unreal/Tests/test_facing.cpp` holds points 1 to 3, `test_holds.cpp` point 5.
- `-SvFeet=<file>` writes where the feet are in every frame, for points 4 and 6.

## Revisit trigger

The match comes to this build and a kill is refused that its player saw as aimed.
