---
id: ADR-0028
title: The game moves to Unreal Engine 5.9, rule by rule, held to the Godot build
version: 1.0.0
status: accepted
owner: Technical Director
last_updated: 2026-12-28
depends_on: [ADR-0011, ADR-0002, ADR-0005, ADR-0027, DOC-SCOPE-FENCE]
supersedes: ADR-0011
---

# ADR-0028 — The game moves to Unreal Engine 5.9, rule by rule, held to the Godot build

- **Status:** accepted. **The move has begun and the game has not moved**: what runs is the Godot
  build, until the gate in [`UNREAL_MIGRATION.md`](../../40_backlog/UNREAL_MIGRATION.md) §4 is met.
- **Date:** 2026-12-28
- **Deciders:** owner, decision 20: *"Ich möchte komplett auf UE5 wechseln. Passe alles an was es
  gibt."* The Technical Director had advised against it on the same day, and says so below.

## Context

ADR-0001 rejected Unreal and ADR-0011 restated that. The reason to reopen it is the owner's standing
wish for a game that looks like a finished large production. The same district and the same figures
were rendered in both engines: with the same files the two are close, and Unreal is ahead in water,
in soft shadow, and above all in strand hair and MetaHuman heads, which Godot has no counterpart for.

**The constraint that makes the easy answer wrong is that a game already exists.** About 38 000 lines
of GDScript decide a match that the owner has played and corrected from the controls for months, and
51 000 lines of tests say what those corrections were. A rewrite that starts from the design documents
would lose every one of them that lives only in the code.

**Three facts were measured before writing this**, on the owner's machine with a project of one empty
module: the installed compiler (MSVC 14.51) is on Unreal 5.9's ban list for a miscompile, so no
Unreal C++ builds there until 14.50 is installed; the launcher's engine carries no server binaries,
and server targets need an engine built from source; and a hosted CI runner has no Unreal.

## Options considered

| Option | Pros | Cons | Verdict |
|---|---|---|---|
| **A. Stay in Godot** | A playable game today, a free CI, a server that runs anywhere. The pictures differ little | No strand hair, no MetaHuman, and the owner has seen both and chosen | Rejected by the owner's decision |
| **B. Start over in Unreal from the documents** | Idiomatic from the first line; Blueprints for speed | Loses what only the code knows; nothing to compare with, so no way to tell a new bug from an old rule | Rejected |
| **C. Carry the rules over one at a time, and hold each to the Godot build's own answers** | Every rule arrives proven; the old build keeps the game playable and is the measuring stick | Two builds for the length of the move; the rules must be written so they need no engine | **Chosen** |

## Decision

**The game moves to Unreal Engine 5.9, in C++, under `unreal/`, in the order of UNREAL_MIGRATION §3.**

1. **The rule core is plain C++20 and includes nothing of Unreal** (`SottovoceCore`). It keeps metres,
   y up and the tunables' own units; conversion to centimetres and z up happens once, at its border.
   So it builds in seconds with any compiler, and in the CI we already have.
2. **The Godot build is the reference until the gate.** `tools/parity_export.tscn` writes what it
   answers and `unreal/Tests/test_core.cpp` must answer the same. A rule without cases is not carried
   over.
3. **TUNABLES.md stays the one list of numbers.** `gen_cpp.py` writes the C++ side from the same parse.
4. **No rule in a Blueprint.** A Blueprint is a binary file: it cannot be reviewed, searched or
   merged. Blueprints and materials may place, dress and animate; what decides an outcome is C++.
5. **The Godot build gets repairs and nothing new.** A feature built twice is paid for twice.
6. **Everything that is not about an engine stands**: the design laws, the never-do list, the ids, the
   scope fence, server authority (ADR-0002), and the reference as the judge (ADR-0013).

## Consequences

### Positive
- MetaHuman heads and strand hair, Lumen and virtual shadow maps, and an animation system made for
  figures, without building any of them.
- The core stops depending on an engine at all. That was a rule here; now the compiler holds it.

### Negative — stated honestly
- **Nothing the player can feel gets better until the pawn, the network, the crowd and the HUD are
  carried over.** That is most of the game. Every milestone between here and M6 waits for it.
- **The integration suite does not come along.** It boots Godot scenes; its Unreal counterpart has to
  be written, and cannot run on the free CI.
- **A dedicated server needs an engine built from source**, which needs the owner's GitHub account
  linked to Epic's. Until then a server is the editor started with `-server`: enough to develop
  against, not to ship.
- **MetaHuman files stay out of this repository** while it is public (ADR-0027): whether they may be
  passed on as files is not settled. They live in a private repository (owner, 2026-12-28), so a
  clone of this one alone shows plain shapes in their place.
- Unreal is not MIT. Royalties begin above one million US dollars of a product's lifetime gross
  revenue, and Epic's terms govern what is published. None of its source or content is committed here.
- The minimum machine rises. What a match costs in Unreal is **not measured**.

### Neutral / follow-on work required
- ADR-0011's pin stays in force for the Godot build for as long as that build is the reference.
- TDD-01 to TDD-12 describe the Godot build. Each is rewritten in the step that carries its system
  over, not before: a document ahead of its code is how `RISK-AGENT-DRIFT` starts.
- ADR-0026's procedural district ends with the Godot build. US-0110's modelled district and figures
  go to Unreal directly.

## Compliance

- `.ci/test_unreal_core.sh` builds the core without Unreal, refuses an engine header in it, and holds
  it to answers the Godot build gives in the same CI run.
- `.ci/check_generated_code.sh` refuses a `tuning.gen.h` that TUNABLES.md would not write.
- `.ci/check_asset_inventory.sh` refuses an Unreal content file in this repository, MetaHuman or not.
  That no source file under `unreal/` comes from Epic is held by review.

## Revisit trigger

- **The pawn, carried over, does not feel like the Godot pawn to the owner at the controls** (step 3).
  It is the first moment the move can be judged by playing, and the cheapest at which to stop.
- **A full crowd leaves the frame budget on the reference machine** after Unreal's own level-of-detail
  measures are used up (step 5).
