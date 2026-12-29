---
id: ADR-0034
title: A lock is the player's own choice, and confirms nothing
version: 1.0.0
status: accepted
owner: Lead Game Designer
last_updated: 2026-12-29
depends_on: [ADR-0013, ADR-0022, ADR-0024, ADR-0025, ADR-0033, GDD-03-SOCIAL-STEALTH, US-0106]
supersedes: none
---

# ADR-0034 — A lock is the player's own choice, and confirms nothing

- **Status:** accepted and built, in the Unreal build only.
- **Date:** 2026-12-29
- **Deciders:** owner, decision 26: *"Ich würde lieber die Funktion haben auf das Target zu locken damit ich
  nicht ausversehen jemanden in der nähe töte."*
- **Amends:** ADR-0033, whose HUD still said *Identified*; UI_UX_SPEC §5 and GDD-02 §1.2 for the Unreal build.
- **Related:** ADR-0025, whose point 3 this builds and whose questions C and F it answers.

## Context

The Unreal build had carried the old lock over: whoever kept the contract in view for 1.6 s was told
*Identified* and shown a mark over the true body. ADR-0025 had decided against that, because it answers for
the hunter the one question the game asks. And a blow still went to whoever stood nearest, so in a company a
hunter who knew exactly whom they meant struck somebody else.

The two open questions were read up in the reference before building:

- **C, whom a lock takes.** Pressed quickly it takes somebody who runs at once; held, it aims, and letting
  go takes whoever is in the cross. A recorded match shows a small sign over the head of whoever is locked,
  followed across half the map, and no word or colour that tells who it is.
- **F, what it governs.** Stuns as well: while a lock is on, every attempt goes to the one it is on.

## Decision

1. **A lock takes anybody**: the contract, a hunter, one of the street. It looks the same on all of them, is
   told to nobody and pays nothing.
2. **A quick press** takes whoever runs before whoever walks, within `TUN-COMPASS-LOCK-RANGE` and
   `TUN-COMPASS-LOCK-CONE`, and then whoever is least beside the way one looks. **A second press lets go.**
   **Held** longer than `TUN-SPEED-RUN-RESOLVE` it is the crowd-scan as it was, with four corners in the
   middle of the screen; letting go takes whoever is nearest the middle, within `TUN-PURSUIT-SIGHT-RANGE`.
3. **While it is on, a kill and a stun go to that figure or to nobody.** Out of reach no blow is struck,
   whoever stands beside one. Without a lock a blow goes to the nearest, as before.
4. **It ends** with a press, with the death of either, and when a wall has been in between for longer than
   `TUN-SCORE-FOCUS-BREAK-GRACE`. Looking away does not end it.
5. **The sign** is brass, and red while a blow would reach. *Identified*, the filling ring round the Compass
   and the mark over the contract are gone. What helps is the Compass, which glows while the contract is seen.
6. `INPUT-SCAN` is the key: middle mouse and the right stick as before, and `R` in the Unreal build.

**What was rejected:**

- *Locking onto players only*, or colouring the sign by who it is. Either tells a clone from a person.
- *Turning the camera with the one it is on.* Nothing read says the reference does.
- *New tunables.* Every range and time needed was there.

## Consequences

### Positive
- Whoever knows whom they mean strikes them, in the thickest company.
- Being wrong is the player's own mistake again, and costs the contract as ADR-0025 has it.

### Negative — stated honestly
- **Hunting is harder than yesterday**: nothing says any longer that it is the right one.
- A sign over a body is what never-do #12 is careful about. This one shows only what the player chose.
- The stand-ins need no lock, since they know their contract. That waits for the work on the bots.

### Neutral
- `sv::CompassLock` stays in the core: `SCORE-LONGHUNT` counts from it. Nobody is shown it.

## Compliance

- `unreal/Tests/test_lock.cpp`: the locked one dies and the nearer one lives; nobody is struck for somebody
  out of reach; contract and civilian are taken alike and silently; a runner before a walker; a corner, a
  house, a death; a fist too.
- `-SvLocks` presses, lets go and aims in a running match, for its pictures.

## Revisit trigger

The network build, where the client sends whom it selected and the server judges the reach (ADR-0025, 6), or
the owner's word after playing it.
