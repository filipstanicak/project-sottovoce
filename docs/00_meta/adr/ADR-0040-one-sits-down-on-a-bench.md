---
id: ADR-0040
title: One sits down on a bench
version: 1.0.0
status: accepted
owner: Lead Game Designer
last_updated: 2026-12-31
depends_on: [ADR-0013, ADR-0025, ADR-0033, ADR-0035, ADR-0036, ADR-0039, GDD-03-SOCIAL-STEALTH]
supersedes: none
---

# ADR-0040 — One sits down on a bench

- **Status:** accepted and built, in the Unreal build only.
- **Date:** 2026-12-31
- **Deciders:** owner, decision 32: *"1"*, to scenes of their own from above, on a bench and out of a hiding place. This is the second of the three.
- **Amends:** ADR-0036 by seven scenes, and ADR-0035: a stand-in sits down too.

## Context

GDD-03 §4.1.3 has had benches since the first draft, and the Godot build has five of them with three seats each. The Unreal build had
the stone and nobody who could sit on it. A kill of somebody who sits needs somebody who sits, so the rule came first.

## Decision

1. **A press sits one down on the nearest free seat** within `TUN-BLEND-GROUP-JOIN-RADIUS`: `E`, or down on the pad's cross. The body walks there, turns round and
   sits, 1.0 s; the same press or a step gets one up, 0.8 s. A stick held since before the press does not get one up, or nobody
   could walk up to a bench and sit.
2. **Whoever sits is hidden, alone or not** (§4.1.3), from the moment they sit until they begin to get up.
3. **The street sits there by the same rule and on the same seats.** Now and then a company goes to a bench instead of standing about: two of them sit, the
   others stand before it. Stand-ins sit to rest and to watch. Porter and water-carrier never sit: the load is on their backs.
4. **Seven scenes for whoever is struck there**, numbers 31 to 37: one for each persona from before the bench, and one that all six
   have from behind it. The dead stay on it and keep the seat until they are gone. Where there is a wall behind a bench, a blow from
   there plays the scene from the front.
5. **Somebody stunned on a bench falls before it**, and has lost the seat.
6. **Nobody leaps from a roof at somebody who sits** (ADR-0039): there is no way to fall.

**What was rejected:**

- *Sitting down by walking into a bench.* One would sit down in the middle of a flight.
- *The figures that stood on the benches of the map.* They were scenery, could not be struck, and are gone from the five benches.

## Consequences

### Positive
- There is a place to hide where there are no people, and a street that uses it, so that somebody who sits says nothing about who they are.
- A hunter has a reason to look at a bench, and a scene when right.

### Negative — stated honestly
- Whoever sits needs 0.8 s to get up, and a blow takes 1.1 s to arrive. **Sitting is safe from eyes and not from a hunter who knows.**
- Five benches with fifteen seats are few for sixty people. Three of the street sit at any time.

### Neutral
- `kSits`, `kRises` and `kEdge` belong to the clips, so they live beside them in `benches.h` and not among the tunables.
- The Godot build keeps its seats as they are.

## Compliance

- `unreal/Tests/test_benches.cpp`: one seat for one figure; no seat through the back of a bench; hidden while seated and no longer; hands get one up and an old press of the stick
  does not; the right scene from either side of all fifteen seats, with room for it; the dead keep the seat; whoever strikes has got up; whoever is stunned falls before it.
  Fourteen faults were planted one at a time, and each is caught.
- `-SvDuel=<folder> -SvFrom=31` photographs the seven; `bench sit`, `bench before` and `bench behind` in a walk script do it in a match.

## Revisit trigger

The first playtest with several humans: if a bench is where matches are won from, the hiding gets a price before the seats get fewer.
