---
id: ADR-0037
title: Six personas, and each of them looks like somebody to be afraid of
version: 1.1.0
status: accepted
owner: Lead Game Designer
last_updated: 2026-12-30
depends_on: [ADR-0013, ADR-0028, ADR-0036, DOC-SCOPE-FENCE, DOC-IP-GUARDRAILS, BIBLE-ART]
supersedes: none
---

# ADR-0037 — Six personas, and each of them looks like somebody to be afraid of

- **Status:** accepted and built, in the Unreal build only.
- **Date:** 2026-12-30
- **Deciders:** owner, decision 29: *"Ich würde gerne noch eine Art Arzt haben mit einer Pestmaske und sowas ähnliches
  wie den Harlequin und vor allem seine Kill Animationen."* And of the four: *"sie sehen mir nicht gefährlich genug aus."*
- **Amends:** SCOPE_FENCE §1 item 3, ASM-0003 and ART_BIBLE §1.1, for the Unreal build.

## Context

The four personas were people of a trade and nothing else: a leather apron, a street singer's silk. Nobody could
see that every one of them has a contract in the pocket. In the reference all figures wear a trade or a rank as well,
and all of them show at second glance what they are there for: covered faces, dark cloth, blades one can count.

## Decision

1. **Two more personas.** The **Cerusico**, a plague surgeon: a waxed black coat, a wide hat, a black mask with a
   beak, feathers over the shoulders, phials and scalpels on a strap. The **Giullare**, a tumbler: lozenges of red, black and gold, a hood with two
   horns and bells, a white mask that grins, knives for throwing. Each has four kills of their own (ADR-0036): the
   surgeon is careful and silent, the tumbler plays to a gallery, before it and after it.
2. **The four are armed and darker**, and keep their outline and their hue. The Vetraio looks through smoked lenses and
   carries knives across the chest; the Lucerna has no face under the hood and a blade on the pole; the Pesatore wears
   black steel and a patch over one eye; the Cantatrice a half mask, a stiletto and needles in her hair.
3. **Their clones are dressed the same**, to the last knife. What looks dangerous says nothing about who is.
4. **A match has sixty civilians instead of 48**: eight clones of each persona, as `TUN-CROWD-CLONES-PER-PERSONA-MIN`
   asks, and twelve who are nobody's.
5. **Unreal only.** They have no `PERSONA-` id yet, because ids are harvested into the Godot build, which knows four.

**What was rejected:**

- *Making the four into hired blades in armour.* The crowd would have to be an army for them to hide in it.
- *A pale hood, a red sash, a beak on the hood.* IP_GUARDRAILS: that is somebody else's figure. The beak here belongs to
  a physician's mask as they were worn from the seventeenth century on, and the horns to a fool's hood.
- *The bells ringing.* It would give the tumbler away, or else every clone would have to ring. There is no sound yet.

**Amended the same day, by the owner:** *"einen neuen Schnabel der nicht so wellen hat und in Schwarz, er soll richtig Aura
geben."* The beak was the colour of bone and ringed from root to tip. It is one smooth black sweep now, like a raven's, under
two glasses in bronze; three rows of black feathers lie on his shoulders, he stands 1.86 m instead of 1.80, holds
himself upright in a kill and lays his head to one side as a bird does. Every clone of his is made the same way.

**Amended a second time the same day (owner decision 30):** *"ein neues Konzept für ihn, auch als dünnere sportliche Figur. Etwas was
zu der Zeit auch gut passen könnte."* The **Pesatore** of the Unreal build is no longer the round man with a ledger. He is lean and wears
a sword: a slashed jerkin of black waxed leather, a steel gorget, half a cape in his sage green over the left shoulder, a wide beret with a
long plume, a rapier at the hip. His trade is still the scale: eight coins on the strap over his chest, a small balance at the belt, and
he collects what is owed. Two of his four kills are the sword's (ADR-0036). His hue is kept; his outline is new, and none of the other five
has a cape on one side or a plume. A swordsman of the sixteenth century is of the district's own time. *Kept as they were:*
the name, the id, and the Pesatore of the Godot build.

**And all six have airs of their own.** Standing and talking had been one recorded stranger for each. Now the glassmaker works his
fist in his palm, the lamplighter's hood goes slowly round, the singer reaches for a hairpin, the weigher keeps a hand on the
pommel, the surgeon lays his head to one side and the tumbler plays to somebody who is not there. **A clone does exactly the same**, so a gesture says which
persona it is and never who.

## Consequences

### Positive
- A figure in the menu is somebody one wants to be. Six players can be six different people.
- Two outlines nobody else has: a disc over a beak, and two horns.

### Negative — stated honestly
- **A plague doctor is out of his time.** The mask is a hundred years younger than the district.
- **Two hues come near what ART_BIBLE §3.2 keeps for something else**: his violet to the Second Face, the scarlet to the
  red of danger. The first is a dull cape against a bright light; the second is on the screen's edge alone, never in the street.
- Sixty bodies are a quarter more to draw than 48. **What that costs is not known.** *This said until ADR-0038 that no cost
  showed, 7.5 ms a frame against 8.4 to 9.2 before. That was the first run after a rest against later ones, and the first is about
  1 ms faster whatever is drawn.* The reference machine has not been measured either.
- **Every figure's sheets stay in graphics memory**, up to some 350 MB for eleven figures. Before that the engine left some of
  them a blur for good: a clone out of focus beside a player in focus would have told the two apart (law 2).
- With six personas among sixty, each is seen less often than with four among 48: 13 % of the people instead of 17 %.

### Neutral
- The Godot build keeps its four.

## Compliance

- `unreal/Tests/test_duel.cpp` holds every persona to four scenes of its own, `test_round.cpp` and `test_bots.cpp` play
  their matches with sixty people.
- `SvClips.h` does not compile unless every scene of `sv::duel` has a clip.
- `-SvStage=<folder>` photographs all eleven figures through every clip, `-SvDuel=<folder>` all 25 kills.
- `human.py` measures the new clips against what joints can do.

## Revisit trigger

The network build: they need ids on the wire then. And the first playtest with several humans: whether anybody
takes a beak or a pair of horns for a player rather than for one of nine.
