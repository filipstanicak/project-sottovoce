---
id: ADR-0039
title: A kill from above is a leap
version: 1.0.0
status: accepted
owner: Lead Game Designer
last_updated: 2026-12-31
depends_on: [ADR-0013, ADR-0025, ADR-0030, ADR-0036, ADR-0037, GDD-03-SOCIAL-STEALTH]
supersedes: none
---

# ADR-0039 — A kill from above is a leap

- **Status:** accepted and built, in the Unreal build only.
- **Date:** 2026-12-31
- **Deciders:** owner, decision 32: *"1"*, to scenes of their own from above, on a bench and out of a hiding place. This is the first of the three.
- **Amends:** ADR-0036, under which a kill from above played the scene of a run.

## Context

`TUN-KILL-RANGE` is 2.5 m through the air, and the lowest roof is 3 m up. So the bonus for a kill from above could hardly be earned from
one: one had to climb down until it was no longer worth the name. In the reference somebody on a roof is told that he can strike,
strikes, and falls on whoever stands below. It was looked at there and in a recording of a match: offered from 4 to 7 m up
and up to about 8 m off; first the view goes over his shoulder and down, then it cuts to behind the one below, who looks up; he
lands on them, stays there for about a second and a half and gets up.

## Decision

1. **Whoever stands at least `TUN-SCORE-FROMABOVE-HEIGHT` 3 m above somebody, and no further than `TUN-KILL-LEAP-RANGE` 8 m from them,
   leaps at them when he strikes.** The cone, the sight and the pick are those of every kill (ADR-0025): a civilian can be leapt at by mistake,
   and it costs the contract. Nothing may be in the way of the body, and there must be room to land.
2. **The flight is a throw**, with the jump's own strength and the same gravity as everything else. The scene begins while he is in the air
   and the feet arrive 0.75 s into it; what the flight takes longer comes before it. The blade is there at `TUN-KILL-SCENE-CONTACT` as ever.
3. **Six scenes, one for each persona**, in `sv::duel` as numbers 25 to 30, so no number that was there has moved. Whoever stands below
   looks up and throws up their arms before it hits them.
4. **A stun has no such reach**, and `stun_ready` does not light for it. On screen only the key for a kill is shown.
5. **Only the view changes, and only for the two it is between** (ADR-0036): over his shoulder on the way, then low down from behind the other.

**What was rejected:**

- *A height of its own for the leap.* It would be possible to leap without being paid for it, or the reverse. One number says what *above* is.
- *Taking somebody back who has seen it coming.* A kill that has begun is not taken back (ADR-0013). The tell is the roof itself: it costs
  suspicion by the second, and nobody up there is a civilian.
- *Letting a leap reach through awnings and lines.* What stops a body stops this one.

## Consequences

### Positive
- The bonus for a kill from above can be earned from a roof, and climbing leads somewhere.
- It is the best thing to look at that the game has.

### Negative — stated honestly
- **It makes the hunter stronger**, by a reach of 8 m instead of 2.5 m. What it costs him is the roof: +18 suspicion a second, no company to
  hide in, and the Silent and Patient bonuses more often than not. Whether that is enough is for a match with several humans to say.
- The one below can do nothing between the press and the blow, for 1.1 s up to about 2 s.
- Stand-ins stay on the ground (ADR-0035), so none of them does it yet.

### Neutral
- The Godot build keeps its kill as it was. The tunable is carried there and read by nothing.

## Compliance

- `unreal/Tests/test_duel.cpp`: from 3 m up and within 8 m only, through no wall, one scene for both, in the air until it begins, on the spot when
  the feet land; a leap pays the bonus, and a stun reaches nobody from up there.
- `-SvDuel=<folder> -SvFrom=25` photographs the six with their flight; `perch 0` and `perch 1` in a walk script do it in a match.

## Revisit trigger

The first playtest with several humans: if more than one kill in four comes from a roof, the range goes down first.
