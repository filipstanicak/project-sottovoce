---
id: ADR-0038
title: Ten figures wear a MetaHuman's head, under our own hats
version: 1.0.0
status: accepted
owner: Lead Game Designer
last_updated: 2026-12-30
depends_on: [ADR-0027, ADR-0028, ADR-0037, BIBLE-ART]
supersedes: none
---

# ADR-0038 — Ten figures wear a MetaHuman's head, under our own hats

- **Status:** accepted and built, in the Unreal build only.
- **Date:** 2026-12-30
- **Deciders:** owner, decision 31: all figures again, with MetaHuman heads. That they may be used, in the private repository, was
  decision 20.
- **Amends:** ART_BIBLE §6, which knew three sources of art, for the Unreal build.

## Context

The figures' heads came from MakeHuman, with a painted skin and hair laid lock by lock. From across a street they were good. In
a portrait, on the death card and in a kill seen from two metres they looked like dolls: no pores, one kind of eye, a beard like a brush.
The engine brings people measured from real ones, and the project that makes them runs on this machine without any service of Epic's.

A MetaHuman as the engine builds it is a figure of its own, with its own skeleton, its own body and strands for hair. Ours have hats,
hoods, masks and collars cut to their heads, three meshes by distance, and one skeleton that every clip was made for.

## Decision

1. **We take the head and leave the rest.** Shape, skin, eyes, lashes, and the cards of beards, brows and three heads of hair are
   taken out of the engine's own presets and go through our own figure bench. Body, clothes, skeleton and clips stay ours.
2. **All of them share one plan.** Every MetaHuman has the same vertices, so it was worked out once where each lies on our
   first head, to 0.4 mm. By that plan hats, masks, scars and collars found their places without one of them being cut anew.
3. **Ten of eleven.** MetaHuman makes no children: the child keeps the head it had. The Cerusico and the Giullare wear masks, and
   what shows of theirs is little.
4. **The clones wear the same head**, the same beard and the same eyes at the same distance, as ever.
5. **Everybody blinks**, every two to six seconds, each at their own time; a brow is knit over a blow and the lids of the dead
   come down. `FSvFace` does it for a player and a civilian by the same rule, so it says nothing about who is one (law 2).
6. **Nothing of it enters this repository**: not the heads, not what our bench makes of them. They are in `sottovoce-content`.

**What was rejected:**

- *Whole MetaHumans with our clothes on them.* A second skeleton for the same figures, every clip and all 25 kills made again, and
  the hands of a hundred gestures.
- *Strands instead of cards for beards and hair.* They were made for a handful of people near a camera. Here are sixty.
- *Epic's service for finer skin and a face that can speak.* It wants the owner's sign-in and sends each face to Epic. Nobody
  speaks in this game. What is here was made on this machine, from pictures of about a thousand dots across.
- *Keeping our own heads for the crowd and the new ones for players.* It would show at a glance who is a player.

## Consequences

### Positive
- A face can be told from another by its bones and its age, not only by a hat.
- The persona is no harder to read: outline, hue and clothes are as they were.

### Negative — stated honestly
- **The figures now depend on files we may not pass on.** A clone of this repository alone shows plain shapes, as before
  (ADR-0028); without the private one nobody can build these heads again except from an installed engine.
- **They are Epic's presets**, ten faces that anybody with the engine may use as well. Whoever knows them will know them.
- **Every figure is heavier near by**: 60 000 to 99 000 triangles within 14 m, up to 20 500 beyond that and up to 5 400 beyond 34 m,
  each mesh within the size ART_BIBLE §5 allows it. Unreal changes them at 14 and 34 m where that table says 9 and 26, so between
  26 and 34 m a figure is heavier than the table allows, as it was before these heads. **It costs about 0.3 ms a frame in the open and 0.5 ms hidden in a
  company**: 9.0 against 8.7 ms, and 10.5 against 10.1. Old and new heads by turns in one folder with one program, five runs,
  1920 × 1080 on the owner's machine. *Corrected on the day it was written: this said that no cost showed. The new heads had always
  been measured first, and the first run after a rest is about 1 ms faster than any that follows. Leave the first run out, and take turns.*

### Neutral
- The Godot build keeps its procedural figures.
- Our own heads can still be made: the bench takes them when it is told to.

## Compliance

- `.ci/check_asset_inventory.sh` refuses an Unreal content file in this repository.
- A face moves by its materials' leave: one whose material is not *used with morph targets* is drawn plain grey for as long as it
  moves, which a picture of a face at rest does not show. Found by photographing ten seconds of somebody standing still.
- `-SvPortrait` photographs one face, `-SvStage=<folder>` all eleven figures through every clip, `-SvDuel=<folder>` all 25 kills.

## Revisit trigger

The owner wants faces of his own rather than presets, or a figure is to speak: both need Epic's service. Or the frame time on
the reference machine, which has not been measured, says a head is too dear.
