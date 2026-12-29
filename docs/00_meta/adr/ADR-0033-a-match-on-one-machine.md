---
id: ADR-0033
title: A match on one machine, with the reference's menus and HUD
version: 1.0.0
status: accepted
owner: Lead Game Designer
last_updated: 2026-12-29
depends_on: [ADR-0013, ADR-0023, ADR-0024, ADR-0025, ADR-0028, ADR-0032, BIBLE-UI-UX, GDD-06-UI-AUDIO, GDD-04-ABILITIES, DOC-IP-GUARDRAILS]
supersedes: none
---

# ADR-0033 — A match on one machine, with the reference's menus and HUD

- **Status:** accepted and built, in the Unreal build only.
- **Date:** 2026-12-29
- **Deciders:** owner, decision 25: *"…das Spiel danach anpasst, von Punktesystem, zu UI, zu Menü"*.
- **Amends:** UI_UX_SPEC §1.1 for the Unreal build. The Godot build keeps its layout.
- **Related:** ADR-0025 (the hunter picks the figure), which this is the first build to follow.

## Context

The rules had been carried into the Unreal core one by one and nothing played them. A menu, a HUD and a
kill cannot be judged as a list of functions, and the network (step 4 of UNREAL_MIGRATION) is weeks of work
that none of the three needs.

## Decision

1. **`sv::Round` is a whole match on one machine**, in the core and without a line of Unreal: six players,
   five of them played by the machine, 48 people of the street in companies, countdown, contracts, eight
   minutes, results. It asks the core's own rules for every kill, stun, chase and point and holds none twice.
2. **It is the first host of the rules, not a second set of them.** The server's match takes its place when
   there is a network. What it decides today, it decides where the server will: the screen only ever reads
   it, through one list, `FSvView`.
3. **The hunter picks the figure** (ADR-0025). A wrong civilian dies, costs the contract, and pays the prey
   a lure if they stood near and it wore their face.
4. **The menus and the HUD carry what the reference's carry, where it carries it**: clock and big news at the
   top centre, one's own place and the number of pursuers top left with the escape bar under them, the
   contract top right with its meter and chase bar, tricks bottom left with the small news above them, the
   Compass bottom centre, points in the middle that then add up. A main menu with the figure standing in it,
   figures, controls, options, pause, and results on three pages: standings, highlights, one's own score.
5. **How it looks is ours**: colours, plates, signs, type and words (IP_GUARDRAILS §1). Nothing is copied from
   a screen.
6. **Cinderfall and Second Face are the kit.** Cinderfall as ADR-0023 has it. Second Face as GDD-04 §3.2 has
   it, its first build anywhere: the face of whoever stands nearest, for fifteen seconds, gone at a sprint,
   a kill or a blow. The portrait on others' screens keeps showing the dealt face, so it can be seen through.

**What was rejected:**

- *Waiting for the network.* Everything here would be judged weeks later, and all at once.
- *The match in the engine's own classes.* It could not be played in a test, and two whole matches are
  played in the core's tests in a few seconds.
- *Our own HUD layout, moved over.* The owner asked for the reference's.

## Consequences

### Positive
- **The Unreal build can be played**: `unreal.bat`, and Play.
- A match is a test: the same seed plays the same match, and every kill in its log is one that was told.
- Second Face makes *Masked* a bonus that can be earned.

### Negative — stated honestly
- **The stand-ins are no measure of balance.** *(Until ADR-0035 they knew where their
  contract was. Now they know what a player knows, and are still no measure.)*
- The kill and the stun are judged from where the camera looks and not from the body: owner decision 24.
- Carts, stalls and pots stop the player's body in the engine only: the core's solids do not hold them, so a
  server would not know them.
- Benches to blend on, the Lunge, sound and a lobby are missing here. Godot has the first two. *(Walking
  along inside a group was on this list until 2026-12-29: `sv::follow`, `unreal/Tests/test_follow.cpp`.)*

### Neutral
- Five stand-ins and 48 civilians are what looked right. The crowd's real number is step 5.

## Compliance

- `unreal/Tests/test_round.cpp`: ways that go round walls, a kill, a civilian, a burial, a stun, the smoke,
  the second face, one seed one match, and two whole matches.
- `-SvHands` presses real keys from the main menu into a match, through it and back.

## Revisit trigger

The server's match, which replaces `sv::Round`, or the owner's word after playing it.
