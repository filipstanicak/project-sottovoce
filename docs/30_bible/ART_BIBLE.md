---
id: BIBLE-ART
title: Art Bible
version: 0.2.0
status: draft
owner: Lead Game Designer
last_updated: 2026-12-28
depends_on: [GDD-03-SOCIAL-STEALTH, GDD-05-LEVEL, DOC-IP-GUARDRAILS, BIBLE-ANIMATION-SPEC]
---

# Art Bible

> **Context restated.** Project Sottovoce is a social-stealth game whose core promise is that a
> player is indistinguishable from the 8–12 **clones** of their persona in a crowd of 60–90.
> Players identify each other by **shape and behaviour**, never by a rendered marker. There are
> no nameplates, no minimap, and the only through-geometry effect in the game is the Exposed
> outline — which is a punishment.
>
> **The art's job is therefore unusual: it must make four characters instantly distinguishable
> from *each other* and completely indistinguishable from *their own copies*.**

---

## 1. Silhouette-first persona design

> **Every persona must be identifiable from its silhouette alone, in solid black, at 40 m, in
> motion, partially occluded by a crowd.**

Identification at that distance is a **shape** problem, not a costume problem. Texture, colour
and detail are invisible at 40 m; outline is not.

### 1.1 The four silhouettes

Chosen for orthogonality on two axes (height, width) plus one distinguishing appendage
(ASM-0003). Fiction was chosen *afterwards* to justify the shapes.

| Persona | Silhouette class | Height | Width | Distinguishing feature |
|---|---|---|---|---|
| **Vetraio** (Glasswright) | `LOW_BROAD` | 1.68 m | Widest at shoulder | Leather apron, goggles on brow — mass concentrated high |
| **Cantatrice** (Street Singer) | `FLOOR_TRIANGLE` | 1.72 m | Widest at floor | Bell skirt, tall coiled headdress — a triangle standing on its base |
| **Lucerna** (Lamp-Tender) | `TALL_THIN` | 1.89 m | Narrowest | Hooded cloak + **long wick-pole breaking the head line** |
| **Pesatore** (Weighmaster) | `ROUND_MID` | 1.75 m | Even, rounded | Flat cap, ledger box under one arm — a rounded rectangle |

```
     LOW_BROAD      FLOOR_TRIANGLE     TALL_THIN        ROUND_MID
                                          |
       ___             ___                O                ___
      /   \             O                /|\              (   )
     |=====|           /|\              / | \             |   |
     |     |          / | \            |  |  |            |[ ]|
      |   |          /  |  \           |  |  |            |   |
      |   |         /___|___\          |  |  |            |   |
      ‾‾ ‾‾        /_________\          ‾‾ ‾‾              ‾‾ ‾‾
     wide top      wide bottom       pole line          even mass
```

**The `TALL_THIN` pole line is the single most readable feature in the cast**, because a vertical
element above the head survives crowd occlusion better than anything at torso height. It is
deliberately given to the tallest persona so the two cues reinforce.

**In the Unreal build there are six (ADR-0037).** The **Cerusico** (Plague Surgeon) is a wide flat disc over a black beak, 1.86 m,
feathered shoulders and a long straight coat below; the **Giullare** (Tumbler) two horns that part above the head, 1.72 m, a dagged skirt over thin
legs. Neither outline occurs a second time. **And each of the six shows what they are there for**: a face one cannot
read (lenses, a hood, a brim, a mask), dark cloth, and blades in plain sight, all of them on the clones as well.
Never a pale hood with a red sash (IP_GUARDRAILS).
**The Pesatore there is another man than in §1.1's table**: lean, 1.75 m, a wide tilted beret with a plume, half a cape over the left shoulder and
a rapier that stands out behind the hip. The round middle with the ledger box is the Godot build's.

### 1.2 The silhouette test

Run at every art milestone, and it is a **gate**, not a review note:

1. Render all four personas in solid black on white, at 40 m equivalent scale.
2. Render each in three poses: idle, mid-blend-walk-stride, turning.
3. Occlude the lower 40 % with a crowd silhouette band.
4. Show to five people who have not seen the game. **All four must be distinguished with ≥ 90 %
   accuracy.**

`test_persona_silhouettes.gd` asserts the four `PersonaData.silhouette` enum values
differ; the perceptual half needs humans.

### 1.3 The scale anchor

`ARCH-CHILD` exists specifically as a **negative silhouette**: unmistakably non-player scale, so
the eye is trained to size-check before shape-check. This is why five filler archetypes exist
rather than three — the crowd needs shapes that are *definitively not a player*.

---

## 2. Clone identity — the rule that overrides everything

> **A clone is visually identical to a player of that persona. Not similar. Identical.**

| Rule | Consequence of breaking it |
|---|---|
| Same mesh, materials, shader, animation set | Players learn the difference within one session; anonymity is dead |
| **No per-instance variation on clones** — no colour tint, no accessory shuffle, no scale jitter | Any variation the player cannot also have is a discriminator |
| No reduced-bone rig within `TUN-COMPASS-RANGE-MAX` 60 m | Gait differences are visible in peripheral vision |
| Clone appearance is derived from `match_seed`, identical on every peer (ASM-0025) | "I saw a Lucerna by the furnace" becomes a lie; the social layer breaks |

### 2.1 Why cosmetics are design-blocked, not deferred

The instinct is to add per-instance variety so the crowd looks less like a lineup. **That
instinct is the exact failure mode**, and it is why cosmetics are blocked in
[`../00_meta/SCOPE_FENCE.md`](../00_meta/SCOPE_FENCE.md) OUT #3 pending a *design* answer rather
than art time.

The unblocking design is **crowd-wide propagation**: a cosmetic you equip also appears on your
clones. Genuinely interesting, entirely unbuilt.

Crowd variety in MVP comes from the **five filler archetypes** instead — they can vary freely,
because no player can be one.

---

## 3. The colour-language law

> **Colour carries exactly three meanings in this game. Nothing decorative may use those hues.**

| Meaning | Hues | Used by |
|---|---|---|
| **Persona identity** | Four reserved hues, one per persona | **The clothing of every persona body, player and clone alike** (US-0101, `PersonaData.identity_hue`), Exposed outline, Noticed tint, contract portrait |
| **Suspicion tint** | Saturation and rim intensity on the identity hue | Render state |
| **Ability tells** | Cinderfall orange, Whisperbolt steel-white, Second Face violet shimmer | VFX only |

Everything else — architecture, props, NPC clothing, terrain, UI chrome — lives in a
**desaturated warm-neutral range**: stone, plaster, terracotta, weathered timber, dull brass.

### 3.1 Why this is severe

The Noticed tint is a **12 % desaturation shift plus a low-intensity rim light**, tuned to be
visible *only against its own crowd*. If a market awning uses the Vetraio identity hue at similar
saturation, the tint becomes unreadable in that market — a gameplay dead zone created by set
dressing, invisible to whoever placed the awning.

**Held since 2026-11-16 by `test_the_dressing_keeps_the_rules_of_the_place.gd`** (ADR-0026): every
colour the district is painted in lives in `WorldPalette`, and none may come within 18° of a
persona's hue unless it is clearly greyer than that persona. *This paragraph named
`test_no_reserved_hues_in_environment.gd` *(no such file)* from M0, sampling albedo textures; neither the test nor
a texture ever existed (trap 14). The first run of the real one found the canal in the Vetraio's
own teal.*

### 3.2 The reserved palette

| Reserved for | Hue | Notes |
|---|---|---|
| `PERSONA-VETRAIO` | Teal | (0.42, 0.58, 0.62) |
| `PERSONA-CANTATRICE` | Rose | (0.66, 0.36, 0.44) |
| `PERSONA-LUCERNA` | Yellow | (0.78, 0.66, 0.32) |
| `PERSONA-PESATORE` | Olive green | (0.44, 0.50, 0.36) |
| Cerusico (Unreal only) | Violet | (0.46, 0.36, 0.60): his cape alone, the coat is black |
| Giullare (Unreal only) | Scarlet | (0.72, 0.22, 0.13), broken by black and gold |
| Ability — Cinderfall | Hot orange | The only fire-bright value in the game |
| Ability — Whisperbolt | Steel white | |
| Ability — Second Face | Violet | |
| Danger / Exposed vignette | Deep red | Screen-edge only, never in world |

**The persona hues are `PersonaData.identity_hue` in `data/personas/`; the table quotes them.** *Until
2026-12-28 it named four other colours (amber, rose, cyan, jade), which no persona ever wore.*

The interface's exact values live in `Palette` ([`UI_UX_SPEC.md`](UI_UX_SPEC.md) §7) with colourblind variants.
**No widget or material names a colour literal.**

---

## 4. Environment art direction

Renaissance-Italian glassmakers' quarter. The direction serves legibility first.

| Principle | Application |
|---|---|
| **Value over hue** | Readability comes from light/dark contrast, not colour contrast, so the reserved hues stay unique |
| **Horizontal banding** | Buildings read as clear strata (street / balcony / roof), so the vertical layer a player occupies is instantly legible |
| **Silhouette-clean architecture** | No busy rooflines. A player on a roof must be a clear shape against sky |
| **Warm interiors, cool exteriors** | Furnaces glow; streets are cool. Gives depth cueing without saturated colour |
| **Sparse decoration at eye height** | 1.4–1.9 m is where players read other players. Keep it clean |
| **Density reads as density** | A dense zone should *look* dense from 30 m, so players can route toward safety without checking a HUD |

### 4.1 The eye-height rule

Between **1.4 m and 1.9 m**, environment art is deliberately quiet: no high-frequency patterns,
no strong value contrast, no reserved hues. That band is where the game is played, and clutter
there costs identification accuracy directly.

Furniture below 0.9 m (vaultable) and detail above 2.3 m (out of the reading band) can be as rich
as the budget allows.

---

## 5. Budgets

Reference machine: [`PERFORMANCE_BUDGET.md`](PERFORMANCE_BUDGET.md) §5.1, 1080p/60,
`TUN-PERF-RENDER-BUDGET` 9.0 ms. **The three figure rows are ADR-0027's (2026-12-28)**; one flat limit
of 8 000 stood here before, which priced every figure as if it stood next to the camera.

| Asset | Tris | Textures | Notes |
|---|---|---|---|
| A figure, persona or filler, nearer than 9 m | ≤ 100 000 | one 2048² atlas, shared by the three meshes | A face is read at this distance |
| … from 9 m to 26 m | ≤ 22 000 | the same | The same figure, its own coarser mesh |
| … beyond 26 m | ≤ 7 000 | the same | **Most of the ninety stand here** |
| Building module | ≤ 3 000 | shared 2048² atlas | |
| Prop (stall, bench, cart) | ≤ 800 | shared atlas | |
| Blend prop (hay cart, well, wardrobe) | ≤ 1 500 | own 512² | 5 on the map; must read as interactable |
| VFX (Cinderfall cloud) | — | 512² flipbook | |

### 5.1 The crowd is the budget

Ninety figures at the near limit would be **nine million triangles of characters alone**. That is the
whole reason for:

- Three meshes for each figure, by distance (ADR-0027). They are the drawing's own bands:
  `TUN-PERF-CROWD-LOD-NEAR/MID/FAR` are how often the server moves an NPC, and stay what they were
- A shared material per persona so the crowd batches
- **No per-instance material variation** — which the clone rule already requires, so the
  performance constraint and the design constraint agree

> **LOD may reduce fidelity. It may never change silhouette or gait inside
> `TUN-COMPASS-RANGE-MAX` 60 m**, because that is the distance at which players are trying to
> distinguish clones from humans. `test_anim_lod_silhouette.gd` *(no such file)* compares rendered silhouettes at
> each band boundary.

---

## 6. What art is made of

**Three sources, and nothing else** ([`../00_meta/IP_GUARDRAILS.md`](../00_meta/IP_GUARDRAILS.md) §4,
[ADR-0027](../00_meta/adr/ADR-0027-licensed-files-and-three-distances.md)):

1. **Geometry and materials built by code** — the generated map (ASM-0029), `DistrictDressing`, and
   the figures the game draws today.
2. **Files made in this project**, modelled or painted by its own tools.
3. **Files by others under CC0 or CC BY 4.0**, as raw material: a head, a head of hair, a recorded
   walk, a texture. With their licence row, text and credit in the same pull request.

**In the Unreal build there is a fourth** ([ADR-0038](../00_meta/adr/ADR-0038-heads-from-metahuman.md)): heads, skins, eyes and
beards out of the engine's own MetaHuman presets. Whether they may be passed on as files is not settled, so they are in the
private content repository alone, and never here.

*Until 2026-12-28 this section was called "Placeholder art standards" and said "No downloaded models,
ever". The owner lifted that; what stands is §8, and that a licence must let us pass the file on,
because this repository is public.*

> **SINCE 2026-11-16 THE PROCEDURAL HALF OF THAT SENTENCE IS THE ART PASS** (ADR-0026, owner
> decision 18). §6.2's materials are still what the *generated map* is painted in, and they are
> now a vocabulary rather than a picture: `DistrictDressing` reads them and builds the district
> a player sees. §6.3 is the mapping.

### 6.1 Greybox personas

Silhouette differentiation achieved with **scale and attached primitives**, which is sufficient
to playtest the entire anonymity system:

| Persona | Greybox construction |
|---|---|
| Vetraio | Capsule, 1.68 m, ×1.4 shoulder scale, box on chest |
| Cantatrice | Capsule + cone skirt, 1.72 m, sphere on head |
| Lucerna | Capsule, 1.89 m, ×0.8 width, **cylinder pole 0.9 m above head** |
| Pesatore | Capsule, 1.75 m, uniform, box under arm |

> **SINCE US-0109 THEY ARE JOINTED FIGURES, NOT CAPSULES** (ADR-0026): one skeleton in each
> persona's proportions, dressed in what makes its silhouette — the table's capsule-and-box
> rows became a yoke and apron, a bell skirt and coiled hair, a hood and pole, a round middle
> with a cap and ledger. **The claims are the same and are held to the same test.** The five
> filler archetypes of §1.3 have shapes too: a child, a fishwife, a mendicant, a porter and a
> water-carrier, in homespun.
>
> **ALL FOUR ARE BUILT (`PersonaBody`, US-0046) AND WORN IN A MATCH AS OF US-0101**, in their
> identity hues on the clothing and neutral on the props — every Lucerna the same yellow, so a
> colour is a persona property and never an instance one (GDD-03 §6.3 rule 6). `GreyboxBody` is
> retired; a `PersonaBody` with no persona draws its generic figure, which every body wears until
> the client holds both the seed and the roster. **The note below is the M1 record.**
>
> ~~**NONE OF THE FOUR IS BUILT YET, AND THE M1 PLACEHOLDER IS NOT ONE OF THEM.**~~
> `GreyboxBody` (US-0091) draws a deliberately generic figure — a capsule the size of the
> collider, a head and a chest marker so facing can be read. It makes no silhouette claim,
> because each row below *is* a claim that has to survive §1.2 at 40 m in solid black, and
> asserting one untested would quietly start `PERSONA-*` work that belongs to US-0039 along with
> its clone-parity rules.

**These four greybox shapes are built to pass the §1.2 silhouette test.** That is the point: if the
greybox fails it, no amount of art will fix it, and if it passes, art is polish rather than rescue.

### 6.2 Greybox material set

| Material | Colour role | Applied to |
|---|---|---|
| `MAT-GREY-FLOOR` | Neutral mid-grey | Walkable street |
| `MAT-GREY-WALL` | Lighter grey | Non-climbable walls |
| `MAT-CLIMB` | **Desaturated blue** | Every climbable façade |
| `MAT-VAULT` | **Desaturated yellow** | Every 0.9 m vaultable surface |
| `MAT-BLEND` | **Desaturated green** | Blend props and pocket markers |
| `MAT-GREY-PAWN` | Desaturated plaster | The placeholder body, and one value off `MAT-GREY-WALL` so a pawn against a façade is still a separate shape |
| `MAT-VOID` | Magenta | Out of bounds / error — **must never appear in a playtest build** |

Greybox uses **desaturated** hues deliberately, avoiding the saturated identity hues reserved by
§3.

### 6.3 What the dressing makes of the greybox

`scripts/presentation/world/`, US-0108. Built when a client loads a map, from the scene the
generator wrote; the server never loads it.

| Greybox | Becomes | Why it still says what it said |
|---|---|---|
| `MAT-GREY-FLOOR` | Paving on a square, setts in a street, boards on the balcony — a light grey throughout | The blend net is a white line on it (US-0107) |
| `MAT-GREY-WALL` | Plaster, in one of seven warm colours kept by each building | A wall you cannot climb is smooth |
| `MAT-CLIMB` | **Coursed stone**, cool grey | The climbing language: stone can be climbed, plaster cannot |
| `MAT-VAULT` | A timber counter under an awning, or a stone parapet over a canal | Still counter-high; what was added is above 2.4 m |
| `MAT-BLEND` | A stone bench; a hay cart, crates or a well | The prop is its own mark |
| The drops between floors | **Canals, and a lagoon round the district**: quays, three arched bridges, moorings, boats, islands across the water | A drop is still a drop: the water is a picture of it, not a floor in it |

**In the Unreal build the climbing language is the thing itself** (ADR-0029): a wall is climbed by its
sills, courses, grilles, pipes, creepers, hanging cloths and eaves, of stone or of plaster. Whoever
builds such a thing writes its hold beside it, and nothing may look like a hold and not be one.

**Every colour is in `WorldPalette`** and is held to §3. **Nothing is solid**: decoration stands
where a pawn cannot reach or hangs above head height, and §7.1 is held by adding no collider and
moving no box. **Nothing rises above a roof a pawn can stand on** (§4, *silhouette-clean*): the
roof line a street sees is a tiled eave *under* the top of the wall, and the one roof with a
shape is the bell tower's, 22 m up.

---

## 7. The art pass

Gated by [`../10_gdd/05_level_design.md`](../10_gdd/05_level_design.md) §7.2: **no art work
begins until the greybox map has been playtested and the loop is fun on it.**

> **CROSSED ON 2026-11-16 BY OWNER DECISION 18, AND NOT MET** (ADR-0026). The map has still never
> been played by several humans. What made crossing it affordable is that the art is *derived*:
> a wall the playtest moves takes its windows with it. §7.1 below binds exactly as before.

*The gate's reasoning, as written:* Art is the most
expensive and least reversible work in the project, and a map's quality here is a function of
density, sightlines and metrics — none of which art changes.

### 7.1 What art may not change

| Invariant | Verified by |
|---|---|
| Every traversable surface height | `test_map_metrics.gd` re-run on art geometry |
| Every navmesh boundary | Navmesh diff against the greybox bake |
| Idle anchor and circuit waypoint positions | They are **data** in `MapData` — art cannot move them |
| Named sightlines, ± 2 m | `test_map_sightlines.gd` *(no such file)* |
| Dead-end lengths, alley widths | `test_map_dead_ends.gd`, `test_map_widths.gd` |

**Decorative geometry may not create new cover.** Every art prop is either inside the
navmesh-excluded volume, below 0.9 m (vaultable, therefore not cover), or signed off as a metrics
change with the tests re-run.

---

## 8. IP constraints

Restated because they bind art harder than any other discipline.

| Rule | |
|---|---|
| **No asset from a commercial game.** Ever, anywhere, for any reason | [`../00_meta/IP_GUARDRAILS.md`](../00_meta/IP_GUARDRAILS.md) §4.3 |
| Third-party assets **CC0 or CC BY 4.0**, recorded in `ASSET_LICENSES.md` **in the same commit** | §4.2 |
| Reference photography is research; **importing it makes it an asset** needing a row | §4.4 |
| Fonts are assets | §4.5 |
| No AI-generated assets in shipping builds without an ADR | §4.7 |

### 8.1 The homage boundary, for art specifically

| Case | Verdict |
|---|---|
| Renaissance Italian architecture, period-accurate | ✅ Nobody owns a historical period |
| A hooded figure in period dress | ✅ Functional: hoods make silhouettes readable at 40 m |
| **A hooded figure in a white robe with a red sash and a beaked hood** | ❌ That is a specific character design |
| An amber-lit furnace interior | ✅ |
| A UI that fades to a grid-white loading screen with glitch text | ❌ Trade dress |

**The review question, before any commit that adds a visible asset:**

> ### Ask the review question in
> ### [`../00_meta/IP_GUARDRAILS.md`](../00_meta/IP_GUARDRAILS.md) §5.

If the answer is *yes*, *maybe*, or *I'd have to think about it* — rework it and ask again.

---

## 10. Open questions

| # | Question | Position | Needed by |
|---|---|---|---|
| 1 | Four personas may be too few for crowd variety — 48 of 78 NPCs are clones, so the district is 62 % four repeated shapes. | Filler archetypes carry the variety. If it still reads as a lineup, raise filler and lower clones toward the **8 floor — never below it** ([`../10_gdd/03_social_stealth.md`](../10_gdd/03_social_stealth.md) §13 failure mode 6) | M3 |
| 2 | Is the Noticed tint (12 % desaturation + rim) findable at all in a dense market, or invisible? The gap between "requires comparison" and "imperceptible" is about 5 %. | Needs perceptual testing with real crowds, not a colour picker. First measurable at M3 | M3 |
| 3 | Should personas have distinct *gaits* as well as silhouettes? It would help identification at range — but gait must then be identical between player and clone, adding four more parity clips. | Not for MVP. Revisit if the silhouette test underperforms at 40 m | M4 |
| 4 | The eye-height quiet rule (§4.1) may make the district feel sterile at street level, which is where players spend all their time. | Genuine tension between legibility and atmosphere. Resolve visually at the first art pass; legibility wins if they conflict | M6 |
