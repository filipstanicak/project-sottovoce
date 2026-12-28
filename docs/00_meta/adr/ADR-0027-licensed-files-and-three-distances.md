---
id: ADR-0027
title: Figures may be modelled files, under a free licence, at three distances
version: 1.0.0
status: accepted
owner: Lead Game Designer
last_updated: 2026-12-28
depends_on: [ADR-0026, BIBLE-ART, DOC-IP-GUARDRAILS, DOC-ASSET-LICENSES]
supersedes: none
---

# ADR-0027 — Figures may be modelled files, under a free licence, at three distances

- **Status:** accepted. **Nothing in the game uses it yet**: the figures and the district are being
  modelled on the branch of US-0110 and enter with their own pull request.
- **Date:** 2026-12-28
- **Deciders:** owner. Ready-made heads, hair and recorded walks were allowed when the owner chose to
  stay in this engine; the rule change was put to them in the rules review and accepted whole.
- **Amends:** ADR-0026 (its option B is now taken for figures, clips and textures), ART_BIBLE §5, §6
  and §8, IP_GUARDRAILS §4 rules 1 and 2, SCOPE_FENCE IN #10 and §5.

## Context

ADR-0026 made the whole art pass procedural and named its own way out: *"The owner wants more than
procedural reaches — modelled characters, captured animation, recorded sound: that is option B or D,
with licence rows, and a new ADR."* The owner has asked for that. They compared the figures with the
reference's and asked for faces, hair and movement of that degree of detail.

**The constraint that makes the easy answers wrong is that this repository is public.** A file in it
is a file passed on to anyone, so a licence that allows *use in a game* is not enough: it has to allow
redistribution of the file itself. That rules out the best-known free sources of characters and
motion, whose terms allow the first and forbid the second.

**And one number was in the way.** ART_BIBLE §5 allowed a persona 8 000 triangles because ninety stand
in view, which prices every figure as if it stood next to the camera. A face needs several times that
at two metres and a tenth of it at thirty.

## Options considered

| Option | Pros | Cons | Verdict |
|---|---|---|---|
| **A. Stay procedural** | No licence question; everything is code | A shader and a capsule are not a face; it is what the owner looked at and asked to go beyond | Rejected by the owner's decision |
| **B. Files whose licence allows passing them on (CC0, CC BY 4.0), reshaped into our own figures** | Real heads, hair and recorded walks; the four silhouettes stay ours, because the bodies and clothes are built on the persona's own proportions | A licence row for each source; CC BY needs its credit shown in the game | **Chosen** |
| **C. Free-to-use libraries that forbid redistribution** | The largest choice of motion and characters | Unusable in a public repository; keeping them outside it makes a clone that cannot be built | Rejected |

## Decision

**A figure, a clip or a texture may be a file, if its licence lets us pass the file on: CC0 or
CC BY 4.0, nothing else.** The row in ASSET_LICENSES, the archived licence text and, for CC BY, the
credit in the game arrive in the same pull request as the file — so **the credits screen is built with
the first CC BY file, not at M6.** A source is raw material: the figure made from it keeps the
persona's own silhouette, height and hue, and resembles no character of anybody's.

**One figure is three meshes, and the budget is theirs:**

| Seen from | Triangles, at most | Measured on the nine figures of US-0110 |
|---|---|---|
| nearer than 9 m | 100 000 | 44 000 – 94 000 |
| 9 m to 26 m | 22 000 | 8 000 – 21 000 |
| beyond 26 m | 7 000 | 1 400 – 6 800 |

## Consequences

### Positive

- Faces, hair and walks of a detail that code alone does not reach.
- Two of the art rules stop being false the day the figures land.
- The figure budget says what it protects: the frame, which is `TUN-PERF-RENDER-BUDGET`'s to judge.

### Negative — stated honestly; an ADR with no downsides is an ADR that has not been thought about

- **The repository grows by the size of the files**, and every clone pays for it.
- **CC BY is an obligation that a build can break silently**: a credits screen nobody opens still has
  to list every source, and nothing but a test will notice a missing one.
- **ADR-0026's cheapness is lost for whatever is modelled**: a wall the first human playtest moves no
  longer takes its windows with it.
- **The clone rule gets harder to hold.** A modelled face that works a trade, and a recorded walk, are
  each one more thing a player's figure could do differently from its clones.

### Neutral / follow-on work required

- US-0110 brings the figures and the district in, with their rows, texts and the credits screen.
- The three distances may not change silhouette or gait: ART_BIBLE §5.1 binds as before.

## Compliance

- `.ci/check_asset_inventory.sh`: a file under `assets/` without a row fails the build, both ways.
- Every CC BY row has its credit under `credits.*` in `data/strings/en.csv`, and the credits screen
  shows it. **To be held by a test in the pull request that adds the first such file.**
- The three triangle limits: **to be held by a test in the pull request that adds the figures.**

## Revisit trigger

- **A frame on the reference machine (PERFORMANCE_BUDGET §1) leaves `TUN-PERF-RENDER-BUDGET`**: the
  distances move closer before a figure is taken out of the crowd.
- **A source changes its licence or proves mislabelled**: its files leave the same day.
