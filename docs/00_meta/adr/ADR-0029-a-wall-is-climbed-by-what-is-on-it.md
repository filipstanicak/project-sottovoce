---
id: ADR-0029
title: A wall is climbed by what is on it, hold by hold
version: 1.0.0
status: accepted
owner: Lead Game Designer
last_updated: 2026-12-28
depends_on: [ADR-0013, ADR-0028, GDD-02-PLAYER, TDD-06-PAWN, BIBLE-ART]
supersedes: none
---

# ADR-0029 — A wall is climbed by what is on it, hold by hold

- **Status:** accepted, and built in the Unreal core and pawn. **The owner has not climbed with it yet**,
  and the four numbers below are measured on the district, not felt.
- **Date:** 2026-12-28
- **Deciders:** owner, decision 22: *"Wichtig, der Char soll nicht an der Wand einfach wie Spiderman
  hochklettern, sondern er muss schon an einem Vorhang, Fensterbank, usw... sich greifen können."*
- **Amends:** GDD-02 §7.2 row 6 and ART_BIBLE §7.2's climbing language, in the Unreal build only.

## Context

Until now a wall was climbable or it was not. Pressing traverse at a climbable one took the pawn
straight up its face at `TUN-MOVE-CLIMB`, whatever was or was not there to hold. On a grey box that
was readable. On the modelled district, with sills, courses, grilles and pipes on every front, a
figure whose hands close on bare plaster is the first thing one sees.

The reference climbs by handholds, and its walls say where one can go up (ADR-0013: it wins).

**The constraint that makes the easy answer wrong**: a hold must be where the picture is. Marked by
hand, or guessed from the mesh, the two part company the first time a window moves.

## Options considered

| Option | Pros | Cons | Verdict |
|---|---|---|---|
| **A. Keep the rule and pose the hands onto the nearest ledge** | No change to any rule | The body still goes up where nothing is, and the hands reach for things beside it | Rejected: it hides the fault the owner named |
| **B. Find edges with probes against the collision** | Works on any geometry | The collision is 76 boxes. Every sill and pipe is decoration above it, and giving them colliders breaks "decoration is never solid" | Rejected |
| **C. Whoever builds a sill writes down the hold** | A hold exists exactly where something is drawn, for good; the rule stays pure arithmetic over a table | The district's builder and the game now share a file; a hold on a hand-placed prop must be written by hand | **Chosen** |

## Decision

**A wall is climbed from one hold to the next and never by its own face.**

1. The builder of each front writes its holds as it builds: sills, heads and jambs of windows, string
   courses, grilles, pipes, creepers, door heads, hanging cloths, cornices and eaves. They come to the
   core as `sv/vetraio_holds.gen.h`. Where an awning or a sign stands out from the wall, there is none.
2. From the ground a player takes a hold up to `TUN-TRAVERSE-HOLD-FIRST`, at a run up to
   `TUN-TRAVERSE-HOLD-FIRST-RUNNING`. From there the stick says where: up, down, or hand over hand
   along. **With the stick at rest the player hangs.** Over an eave there is a roof, or no way over it.
3. Down from the last hold is a step to the ground, if the drop is a safe one. Pulling back **and**
   pressing lets go from any height, and nothing else does.
4. A fall is caught at a hold by the same press and the same 0.25 s of lateness as at a ledge.
5. The bare top edge of a wall is a hold: whatever is on its face, one can hang from it.
6. Speed is unchanged: `TUN-MOVE-CLIMB` along the way the body goes, and the suspicion of climbing.
7. **The Godot build keeps its rule.** It gets repairs only (ADR-0028), and its walls have no holds.

## Consequences

### Positive
- Where one can climb is read off the wall, and learned once. That is design law 6.
- **A front without a low hold is open only to a runner**, who has already paid for it (design law 1).
- Hanging still under a sill, or going along a course to another window, is now something one can do.

### Negative — stated honestly
- **Climbing takes more attention.** On the fronts that lead to a roof, a runner who only holds
  forward gets there from about seven metres in ten, in a little over three seconds; elsewhere the player must go along to a window or pipe.
- **Three roofs can no longer be reached from the street**: LampeIsland, LoggiaPier and PesaWeighHouse
  have pitched roofs with nothing to stand on. One can climb their walls and must come down again.
  Before, one stood on an invisible flat top inside the tiles.
- **The two builds now disagree by design**, so no recorded answer covers this rule. It is held by its
  own tests instead, and `.ci/compare_unreal_walk.sh` compares the walk with the holds switched off.
- A player hanging at a sill is a new still figure in the picture. What it does to stealth is unknown
  until several people have played.

### Neutral / follow-on work required
- The holds are 2 273 lines searched linearly for the one pawn that asks. With six players and a
  server, that search belongs behind a grid; it is not measured.
- No NPC climbs, so parity between player and clone is not touched.

## Compliance

- `unreal/Tests/test_holds.cpp` holds every rule above on a wall made for it.
- `unreal/Tests/test_holds_routes.cpp` walks every metre of street front in the district: every wall has
  a way up for somebody who only walks, except the three named here.
- No hold is written by hand in C++: `vetraio_holds.gen.h` is generated from `data/maps/`.

## Revisit trigger

The owner, or any playtester, fails to get up a wall they expected to climb more than now and then; or
a playtest with several humans shows roofs no longer being used.
