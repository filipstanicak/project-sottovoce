---
id: BACKLOG-UNREAL-MIGRATION
title: The move to Unreal — order, state and gate
version: 0.1.0
status: draft
owner: Technical Director
last_updated: 2026-12-29
depends_on: [ADR-0028, BACKLOG-ROADMAP]
---

# The move to Unreal — order, state and gate

Why, and what was rejected: [ADR-0028](../00_meta/adr/ADR-0028-the-game-moves-to-unreal.md). This page is
where the move stands. **A row is done when its proof has run**, not when its code exists.

## 1. Where things live

| | Godot build (the reference) | Unreal build |
|---|---|---|
| Rules that need no engine | `scripts/core/` | `unreal/Source/SottovoceCore/`: plain C++20, no Unreal header |
| Everything that touches the engine | `scripts/`, other folders | `unreal/Source/Sottovoce/` |
| Numbers | `docs/50_tuning/TUNABLES.md` → `.tres` | the same list → `sv/tuning.gen.h` |
| Tests of the rules | `test/unit/` | `unreal/Tests/`, answers recorded from Godot |

Godot skips `unreal/` because of its `.gdignore`.

**The content is a private repository of its own**, `sottovoce-content`, cloned into `unreal/Content/`, which
this one ignores: MetaHuman files must not become public. `.ci/check_asset_inventory.sh` refuses an Unreal
content file here. A clone without it has the code and no models, so **nothing in the code may need a
content file to start**: it stands a plain shape in for what is missing.

## 2. How a rule is carried over

1. Write it in the core. Metres, y up, ticks as integers, chance only from `sv::Rng`.
2. Add its cases to `tools/parity_export.gd`: many, random, seeded, and enough that **every answer the
   rule can give occurs**. A rule with memory is asked a whole sequence and answers after every step.
3. Run both and compare: the two commands are in CLAUDE.md.
4. Plant a fault in the C++, one at a time, and see the comparison go red. One stayed green on
   the first day: no case ever left the spawn rules without a legal point.

The enums keep the Godot order: it is the order on the wire and in the recorded answers.

## 3. The steps

| # | Step | Proof | State |
|---|---|---|---|
| 0 | Decision, the core's shape, the comparison | its cases agree; every planted fault found | **done 2026-12-28** |
| 1 | An Unreal build at all: MSVC 14.50, both modules, an empty level | the editor target builds and opens | **done 2026-12-28**: game and editor targets build, and `unreal.bat` starts it |
| 2 | The rest of the core | §2, rule by rule | **the match's rules are over**: compass and its lock, prey warning, kill, stun, contest, lockouts, rewind, contract ring, chase, suspicion, score, match clock, spawn, camera arm, and 265 of the 310 tunables. 5 241 cases, 35 planted faults. Left: the abilities and their 45 tunables, the tuning invariants, blend, suspicion impulses, the crowd roster and persona deal, launch options |
| 3 | The pawn: 17 states, traversal, camera, input, on the dressed district | the same recorded inputs walk the same path; **the owner's hands** | **begun 2026-12-28**: the walking states, the hop, vault, mantle, climb, drop, ledge grab and gap jump, the camera and the hands, on the dressed district, with a clip for each. **Walls are climbed hold by hold** (ADR-0029), with a jump at the wall and leaps from hold to hold (ADR-0030), which Godot does not do: 54 planted faults, all found. The rules agree on 7 803 cases. `.ci/compare_unreal_walk.sh`: 104 walks of 180 steps, 94 of them within 5 mm; **two end elsewhere**, a landing on a roof's rim and a way that ends inside the slab at the map's edge. The comparison climbs bare walls, as Godot does. Left: the other states; the owner has not tried it, nor anybody a real gamepad |
| 4 | The network: authority, prediction, snapshots, rewind | the four latency profiles of US-0036 | — |
| 5 | The crowd: 78 civilians, clones, groups, benches, startle | the census of US-0103, and the frame time | **begun 2026-12-29**: 60 people (48 until ADR-0037) in companies that walk, stand and talk, run from a killing and are buried out of sight, round everything that stands in the street (ADR-0033). A company hides whoever is in it and walks them along, hands off (US-0107). Benches since 2026-12-31 (ADR-0040). Left: the full number, stall counters, the census |
| 6 | The match: phases, contracts, kill, stun, blend, Cinderfall, the Lunge, score | a whole match by bots, its score log folded in both builds | **begun 2026-12-29**: `sv::Round` plays one whole on one machine, with every rule of step 2, Cinderfall and Second Face (ADR-0033). Left: the server's, blend, the Lunge, the comparison of a log |
| 7 | HUD, results, strings | the HUD probe's pictures side by side | **done for one machine 2026-12-29**: menus, HUD, results, a second reader of the one string table (ADR-0033). Left: a lobby, player names from it, the pictures side by side |
| 8 | Figures and district as final art, MetaHuman heads, sound | the owner's eye | **ten of the eleven figures wear a MetaHuman's head since 2026-12-30** (ADR-0038), the child its own; the district is dressed. Sound exists in neither build |
| 9 | A dedicated server | a match over two machines | needs an engine built from source: measured, *Server targets are not currently supported from this engine distribution* |

Steps 2 and 8 need nothing from each other and may run beside the rest.

**What is built new rather than carried over:** climbing by holds and leaping between them, a body
that turns to where it goes (ADR-0031), the bonuses of ADR-0032, scenes, shaders, HUD widgets, the procedural figures and
the integration harness. Their *behaviour* is specified by the GDD and the bibles, which stand.

## 4. The gate: when Godot goes

All of it, and then the owner's word:

- [x] A full match with bots runs in Unreal from countdown to results. *On one machine, 2026-12-29.*
- [ ] Every rule in `scripts/core/` is in the core with its cases, or is named here as not needed.
- [ ] The owner has played both on the same day and would not go back.
- [ ] The frame time on the reference machine is measured with a full crowd.
- [ ] CI builds and tests something that would notice a broken Unreal build.

Then the last Godot commit is tagged, `scripts/`, `scenes/` and `test/` leave in one pull request, and
the recorded answers stay as plain regression tests.

## 5. Waiting on the owner

| Question | Why it matters | Recommendation |
|---|---|---|
| An Epic-linked GitHub account for the engine source | step 9 only | later |
| The four `TUN-TRAVERSE-HOLD-*` values | measured on the district, never felt | climb with them, then say |
