---
id: ADR-0032
title: Every bonus the reference pays, at the reference's price
version: 1.0.0
status: accepted
owner: Lead Game Designer
last_updated: 2026-12-29
depends_on: [ADR-0004, ADR-0013, ADR-0014, ADR-0018, ADR-0028, GDD-07-BALANCE, TUN-INDEX]
supersedes: none
---

# ADR-0032 — Every bonus the reference pays, at the reference's price

- **Status:** accepted, and built in the Unreal core. **No match runs there yet, so nobody has earned one.**
- **Date:** 2026-12-29
- **Deciders:** owner, decision 25: *"…jede einzelne Dokumentation … anschaust und alles was es gibt, und das
  Spiel danach anpasst, von Punktesystem, zu UI, zu Menü"*.
- **Amends:** GDD-07 §3 and TUNABLES §11.

## Context

The published score tables of the reference were read again, row by row, against ours. The stealth ladder,
the stun, the escape and the blended kill agree since ADR-0013, 0014 and 0018. The rest did not:

- Three prices or conditions were off: revenge pays 50, focus asks for three seconds, and a close call is ten
  metres.
- Eight things it pays for, we did not know at all.
- Its variety counts over the match and in steps. Ours counted over a life, so dying took back what a player
  had shown.

## Decision

1. **Changed values, in both builds**, because both read the same table: `TUN-SCORE-VENDETTA` 100 → 50,
   `TUN-SCORE-FOCUS-WINDOW` 6 → 3 s, `TUN-PURSUIT-CLOSECALL-RADIUS` 5 → 10 m.
2. **New, in the Unreal core only** (the Godot build gets repairs only, ADR-0028): `SCORE-FIRSTBLOOD`,
   `SCORE-ACROBATIC`, `SCORE-GROUNDED`, `SCORE-POACHER`, `SCORE-SAVIOR`, `SCORE-CHAIN`, `SCORE-LURE` and
   `SCORE-SHAKEN`. TUNABLES §11 has their prices and conditions. Their wire bytes are appended in both.
3. **Variety pays 200, 400 and 600** at five, ten and fifteen different bonuses of one match.
4. **`SCORE-LONGHUNT` stays**, though the reference has no such row. It takes nothing away from what the
   reference pays, and it is the one price on patience in time (law 4).

## Consequences

### Positive
- Defence pays in more ways than one: a lure, a chain and a double escape are all the prey's (law 5).
- Fifteen of eighteen is a goal for a whole match, and it cannot be reached by one good trick.

### Negative — stated honestly
- **BALANCE_MODEL and GDD-07 §4 were worked out without these.** Their ratios are of the Godot build.
- A first blood rewards haste. It is 50 against 300 for the patient approach, once in a match.

### Decided and not built
- **Streaks** (more points from the third and fifth kill in a row, help after losses) hang on a loadout that
  chooses them, US-0071.
- **Awards after the match** (podium, fewest deaths, never died) feed the reference's levelling. We store
  nothing between matches.

## Compliance

- `unreal/Tests/test_score.cpp` holds each price to its reason, and `test_match.cpp` what both builds share.

## Revisit trigger

The first playtest with several humans in this build.
