---
id: ADR-0036
title: A kill is a scene of its own, and it happens in the street
version: 1.2.0
status: accepted
owner: Lead Game Designer
last_updated: 2026-12-31
depends_on: [ADR-0013, ADR-0024, ADR-0031, ADR-0033, ADR-0034, BIBLE-ANIMATION-SPEC, GDD-03-SOCIAL-STEALTH]
supersedes: none
---

# ADR-0036 — A kill is a scene of its own, and it happens in the street

- **Status:** accepted and built, in the Unreal build only.
- **Date:** 2026-12-30
- **Deciders:** owner, decision 28: *"Das Attentat passiert genau so im Spiel, nur die Kameraperspektive passt sich
  an. Und jeder Char soll einzigartige Attentate bekommen."*
- **Amends:** ANIMATION_SPEC §4.1 and `TUN-FEEL-MAX-COMMIT`, for the Unreal build.
- **Related:** ADR-0013: a kill that has begun is not taken back, which is what allows it to be a scene at all.

## Context

Every kill in the Unreal build was one and the same stab, 1.4 s long, seen from behind one's own back; the other
one fell over by a clip that knew nothing of it. In the reference's matches every kill but the poisoned one is a
short scene. It was measured on a recording that shows four for each of its 21 figures: calm and at a run, each from
the front and from behind. The view cuts 0.1 to 0.3 s after the press, 1.5 to 2.5 m away, no higher than a chest,
and goes slowly round to the killer's face. It lasts 2.1 to 2.9 s, the blade arrives after 0.6 to 1.1 s, the last
0.7 s are a gesture that belongs to that figure alone, and then the view cuts back. Points come up meanwhile,
and the street goes on.

## Decision

1. **Every persona has four of its own**: calm from the front, calm from behind, at a run from the front, at a run
   from behind. One more is shared by all, for somebody who lies on the ground. Seventeen, in `sv::duel`, and
   twenty-five since ADR-0037 brought two more personas. Six more come from above: ADR-0039. Seven more happen on a bench: ADR-0040.
2. **It happens in the world.** The two are brought to the distance and the way of looking the scene was made for, their
   clips run in step, and everybody in the street sees exactly that. They give way to a wall by up to 2 m, and meet
   on the lower ground of the two.
3. **Only the view changes, and only for the two it is between.** `FSvFilm` goes round them on the side from which
   more is seen, over a balustrade or in front of a wall. Whoever stands between is not drawn, on that screen
   alone. Once it is over, the killer has their own view back and the dead one sees whom it was no more.
4. **All of them last `TUN-KILL-SCENE-DURATION` 2.6 s, and the blade arrives after `TUN-KILL-SCENE-CONTACT`
   1.1 s**, whoever does it. No figure kills faster than another.
5. **The clips are made as pairs** (`slayings.py` with the figures' sources): a hand that holds somebody is placed on
   the joint it holds, and again in the game (`FSvDuel`), because the figures are not equally tall.
6. **A child is never struck**: a blow passes it over.

**Amended the same day (owner decision 30).** The new Pesatore fights two of his four with a sword (ADR-0037): from behind a tap of the flat
blade on the shoulder, and through when the other looks round; at a run from the front a parry, a full lunge and a salute. One stands
1.46 m and 1.96 m apart for them, the rest of the scenes 0.40 to 1.18 m, all within `TUN-KILL-RANGE`. The scene's length and the moment of the
blade are the same as everybody's. The sword is gone from his hip while it is in his hand.

**What was rejected:**

- *A scene on the screens of the two alone*, with the street seeing something plainer. The owner ruled it out, and rightly:
  what a witness sees is information (law 2).
- *Scenes of different length.* It would make one persona the better one to play.
- *Taking the clips of a library.* None of the free ones has a pair, and the ones that do may not be passed on.
- *Blood.* Not asked for; the owner's word first.

## Consequences

### Positive
- A kill is worth looking at, and says who did it: the face, the weapon and the gesture are that persona's.
- A witness learns more: which persona it was, for 2.6 s, in the open.

### Negative — stated honestly
- **A killer is held for 2.6 s instead of 1.4 s**, longer than `TUN-FEEL-MAX-COMMIT` allows anything else. It is a
  price on killing in the open, and one can no longer be stunned out of it (ADR-0013).
- While it lasts, neither of the two sees what goes on behind them.
- A kill on a bench or out of a hiding place plays the scene of any other. The reference has its own for those. From above there is one
  since ADR-0039.

### Neutral
- The Godot build keeps its kill as it was: 1.4 s, contact at 0.9 s.

## Compliance

- `unreal/Tests/test_duel.cpp`: four of its own for each, none another's; 3 000 places in the streets, level, from
  above and from below: as far apart as it was made, nobody in a wall; in whole matches both of a kill are in the
  same scene at the same moment; and a hand raised beside a child strikes nobody.
- `-SvDuel=<folder>` photographs all of them at nine moments, from the scene's view and from across the street.
- `tools/blender/duels.py` refuses a pair whose hands miss what they hold, or in which anybody goes into the ground.

## Revisit trigger

The first playtest with several humans: whether 2.6 s are too long to be held, and whether the change of view costs
anybody their bearings.
