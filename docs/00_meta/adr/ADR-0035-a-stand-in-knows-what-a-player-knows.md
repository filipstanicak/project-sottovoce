---
id: ADR-0035
title: A stand-in knows what a player knows
version: 1.0.0
status: accepted
owner: Lead Game Designer
last_updated: 2026-12-29
depends_on: [ADR-0012, ADR-0025, ADR-0033, ADR-0034, GDD-03-SOCIAL-STEALTH, GDD-07-BALANCE]
supersedes: none
---

# ADR-0035 — A stand-in knows what a player knows

- **Status:** accepted and built, in the Unreal build only.
- **Date:** 2026-12-29
- **Deciders:** owner, decision 27: *"Merke dir auch für Später die Bot intelligenz mit laufwegen usw...
  anzupassen"*, taken up the same day.
- **Amends:** ADR-0033, whose stand-ins knew where their contract was.
- **Related:** ADR-0034, whose lock they now use when they strike.

## Context

Until several people play in one match, the stand-ins are who the owner plays against, so they decide what the
game teaches. The first ones walked to their contract's exact place through every wall, never took the wrong
one, and gave somebody hidden seven more seconds. Hiding was worth nothing against them, which is the opposite
of design law 4. Measured over 24 matches of six: 43.6 kills a match, none of them a civilian, 15 s a hunt.

## Decision

1. **A stand-in decides from what a player has**: the shown bearing of the Compass with its wobble, the cone's
   width as a rough distance, the glow, the face in the portrait, the warning, and what can be seen from where
   it stands. `sv::Mind` holds what it has made of that.
2. **It hunts by comparing.** Everybody in view who wears the face is weighed by the glow and by what they do.
   Somebody among others is made out far worse, and that is asked of everybody alike. It strikes when it is
   sure, or when it is tired of waiting, and then it can be a civilian.
3. **It fears.** A stranger who runs at it, or who closes in on it for a while, makes it act before any warning
   does. It fears whom it saw, who need not be its hunter. Then it turns and strikes, or leaves by a way that
   shuns them, out of their sight, and goes to ground in a company.
4. **It walks as the street walks**: from company to company, and along inside one. It runs when the contract is
   far and it is not yet noticed, when it chases, and when it flees.
5. **Three traits make each one different**: nerve, patience and eye, drawn once for the match.
6. **It presses what a player presses.** Reach, cone, penalty and cooldown are the rules' own.
7. **Its numbers are no tunables.** They are how somebody plays, not how the game does, and stay in the code.

**What was rejected:**

- *The same stand-ins with an error thrown in.* A hunter who knows and pretends not to cannot be fooled.
- *A behaviour tree in the engine.* It could not be played in a test, and a match has to be.
- *Difficulty levels.* Nobody has asked, and the traits already spread them.

## Consequences

### Positive
- **Patience wins.** Over 24 matches against them somebody who hides dies 2.2 times, alone at a walk 4.9 times,
  at a run 5.0 times. The same hunter earns 8 469 points at a walk and 3 700 at a run.
- 20.1 kills a match, 1.0 civilians, 28 s a hunt, 12.2 escapes against 2.0 before.
- **Nobody stands in a wall any more.** Companies drew their people through corners; stand-ins that walk along
  made it plain. Now everybody goes round (`Streets::step`), and where it is narrow a company draws in.
- A tree is in the way as far as its kerb, so no way leads through one.

### Negative — stated honestly
- **They are still no measure of balance** (ADR-0033). They show that the rules reward patience against
  somebody who plays like this, not that people play like this.
- **Two things they know better than a player.** Their pace follows the true distance, which a player reads
  off a cone. And once warned, they know their hunter in sight, where a player only gets the direction.
- They stay on the ground: no roofs, no climbing, no Lunge.
- They take a civilian in about one kill of twenty. People will do so more often.

### Neutral
- A body is taken away when the player is far, whether or not a stand-in is near.

## Compliance

- `unreal/Tests/test_bots.cpp`: ways that lead round somebody; a runner startles them and a walker does not;
  they and the street stay out of walls; they go to ground after a flight; hiding beats running, and a crowd
  hides one from them; they take the wrong one at times; they run from whom they
  saw and not from a hunter they were never told of; a walking hunter beats a running one.
- Thirteen faults planted one at a time, each found.

## Revisit trigger

The first playtest with several humans, or roofs for the stand-ins.
