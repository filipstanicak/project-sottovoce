<p align="center">
  <img src=".github/readme/sottovoce-hero.png" alt="Concept art: a crowded street in Vessalia's glassmakers' quarter at dusk, where repeated civilian silhouettes hide the human players." width="100%">
</p>

<h1 align="center">Project Sottovoce</h1>

<p align="center">
  <strong>Up to six killers in one crowd. Each of them is hunting, and each of them is being hunted.</strong>
</p>

<p align="center">
  <a href="https://github.com/filipstanicak/project-sottovoce/actions/workflows/ci.yml"><img alt="CI" src="https://github.com/filipstanicak/project-sottovoce/actions/workflows/ci.yml/badge.svg"></a>
  <img alt="Unreal Engine 5.9" src="https://img.shields.io/badge/Unreal%20Engine-5.9-0E1128?logo=unrealengine&logoColor=white">
  <img alt="C++20" src="https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white">
  <img alt="Status: pre-alpha" src="https://img.shields.io/badge/status-pre--alpha-B77945">
</p>

<p align="center">
  <a href="#the-game">The game</a> ·
  <a href="#what-you-can-play-today">Today</a> ·
  <a href="#run-it">Run it</a> ·
  <a href="#controls">Controls</a> ·
  <a href="#how-it-is-built">How it is built</a> ·
  <a href="#documentation">Documentation</a>
</p>

---

A social-stealth game for 4–6 players in the glassmakers' quarter of Vessalia, a lagoon city that never existed.

You hold a contract on one other player. Somebody you do not know holds one on you. Around you walks a crowd full of people who look exactly like both of you. To find your target you have to read a gait, a pause, a wrong turn, and while you do, somebody is reading yours.

**Speed is a resource that costs anonymity.** That one sentence decides every rule in this game.

<p align="center">
  <img src=".github/readme/match.jpg" alt="A match in the Unreal build: the plague surgeon crosses the square towards a company, a tumbler passes by, the Compass ring round the legs, the contract's portrait at the top right." width="100%">
</p>

## The game

| | |
|---|---|
| **The crowd is a mechanic** | People walk in company, stand and talk, lean, and run from a killing. Each of those tells you something, and each can hide you. |
| **Speed spends anonymity** | Walk, and you are one of many. Run, and your hunter knows. |
| **Everybody hunts and is hunted** | You always owe half your attention to the person behind you. |
| **The prey has teeth** | Whoever recognises their hunter can stun them, lose them or smoke them out. |
| **Patience wins** | A quiet, well-made kill is worth several fast ones. Matches are decided by score, not by kills. |

There is no minimap, and no name hangs over anybody. The Compass narrows the search down; the last step is yours.

<table>
  <tr>
    <td width="50%"><img src=".github/readme/hide.jpg" alt="A player hiding in a company: the group turns grey on their own screen."></td>
    <td width="50%"><img src=".github/readme/climb.jpg" alt="The glassmaker hanging from a cornice below a tiled roof."></td>
  </tr>
  <tr>
    <td><b>Hide in plain sight.</b> Step into a company and it takes you along. You and your group turn grey, on your screen alone.</td>
    <td><b>Climb what is there.</b> Sills, cornices, grilles, pipes and hanging cloths, and a leap from one window to the next. A bare wall stays a bare wall.</td>
  </tr>
  <tr>
    <td><img src=".github/readme/kill.jpg" alt="A kill scene: the tumbler throws up his arms over somebody lying on the square."></td>
    <td><img src=".github/readme/city.jpg" alt="The canal along the square, with boats, balustrades and people."></td>
  </tr>
  <tr>
    <td><b>Every kill is a scene.</b> Each persona has kills nobody else has. They happen in the street, as everybody around sees them; only the two concerned see them up close.</td>
    <td><b>A quarter that lives.</b> An island in a lagoon with market, canal, arcades and furnaces, and 60 people with somewhere to go.</td>
  </tr>
</table>

### Six people with a trade and a contract

<p align="center">
  <img src=".github/readme/cast.jpg" alt="The six personas: glassblower with smoked lenses, lamplighter with a covered face, weigher with a plumed beret and a sword, singer in a half mask, plague surgeon with a beaked mask, tumbler with a grinning mask." width="100%">
</p>

| Vetraio | Lucerna | Pesatore | Cantatrice | Cerusico | Giullare |
|---|---|---|---|---|---|
| The glassblower. Smoked lenses and hot glass. | The lamplighter. No face, and a long reach. | The weigher of the market. What you owe, he collects. | The singer. Those are not hairpins. | The plague surgeon. Hold still, it helps. | The tumbler. He bows before, and after. |

Everybody has four ways to kill that nobody else has. And eight people in the crowd look exactly like each of them, down to the last knife.

## What you can play today

**Pre-alpha.** The game is moving from Godot to Unreal Engine 5.9, rule by rule, so there are two builds, and neither is the whole game yet.

| | Unreal 5.9: where the game is going | Godot 4.7: the reference |
|---|---|---|
| A whole match, from menu to results | ✅ | ✅ |
| Opponents | five stand-ins that hunt, hide and err | walking bots, or people over direct IP |
| Multiplayer | not yet: one machine | ✅ authoritative server, prediction, lag compensation |
| Figures, animation, kill scenes | ✅ | simple figures built in code |
| Climbing by holds, leaping between windows | ✅ | climbs bare walls |
| Locking onto a target | ✅ | ✗ |
| Cinderfall, the smoke | ✅ | ✅ |
| Second Face, the disguise | ✅ | ✗ |
| The Lunge | not yet | ✅ |
| Sound | not yet | not yet |

No match has been played by several people at once so far. That is the next great unknown, and the [roadmap](docs/40_backlog/ROADMAP.md) says so. Where the move stands, step by step: [the move to Unreal](docs/40_backlog/UNREAL_MIGRATION.md).

## Run it

### The Unreal build

You need Windows, Unreal Engine 5.9 and Visual Studio with the C++ tools.

```powershell
git clone https://github.com/filipstanicak/project-sottovoce.git
cd project-sottovoce
.\unreal.bat
```

> [!IMPORTANT]
> The figures and the district live in a private content repository, because some of its files may not be passed on. Without it you get all of the code and the rules, but plain shapes instead of the pictures above.

### The Godot build

You need Windows and [Godot 4.7.1](https://godotengine.org/download/archive/4.7.1-stable/). Set the `GODOT` path at the top of `play.bat` and `sandbox.bat`, then:

```powershell
.\play.bat
```

That starts a server, three bots and your client, and shuts all of them down when you close the window. `.\sandbox.bat` starts a small courtyard to try things out in. Both files explain their options in their first lines.

## Controls

For the Unreal build. A gamepad works as well.

| Input | Action |
|---|---|
| `W A S D`, mouse | Move, look |
| `Shift` | Run; tap, then hold: sprint |
| `Ctrl` | Walk slowly, as the crowd does |
| `Space` | Vault, jump at a wall, leap from hold to hold |
| `R` or middle mouse | Press: lock onto somebody. Hold: aim |
| Left mouse | Kill |
| Right mouse | Stun |
| `Q` / `F` | Cinderfall / Second Face |
| `Tab` | Standings |
| `Esc` | Pause |

## How it is built

```
            what a player sees            Sottovoce          Unreal: figures, camera, HUD, district
                    ▲
            what is true                  SottovoceCore      plain C++20, without a line of Unreal in it
                    ▲
            what a number is              docs/50_tuning     one list, read by both builds
```

- **The rules know no engine.** Suspicion, contracts, kills, stuns, score and climbing are plain C++20 that compiles with `g++` in seconds.
- **The old build checks the new one.** Thousands of recorded cases from the Godot build are put to the C++ rules on every pull request, and the answers have to agree.
- **No number hides in code.** Every value that changes how the game plays has an ID and a row in [TUNABLES](docs/50_tuning/TUNABLES.md).
- **Bodies are held to human limits.** Clips are measured against real joint ranges, feet roll over the ball, and shoulders follow the arm: [the animation specification](docs/30_bible/ANIMATION_SPEC.md).
- **The laws are tests.** Architecture guards fail the build when a rule of the project is broken, whoever breaks it.

## Documentation

| If you want to know… | Read |
|---|---|
| what this game is about | [Vision and the six design laws](docs/10_gdd/01_vision.md) |
| how hiding, suspicion and the Compass work | [Social stealth](docs/10_gdd/03_social_stealth.md) |
| why something is the way it is | [The decision log](docs/00_meta/DECISION_LOG.md) and [its records](docs/00_meta/adr/) |
| how it should look | [Art bible](docs/30_bible/ART_BIBLE.md) |
| what belongs in it and what does not | [Scope fence](docs/00_meta/SCOPE_FENCE.md) |
| everything else | [The index](docs/README.md) |

Before changing anything, read [CLAUDE.md](CLAUDE.md), the project's operating manual.

## Credits

- **Walking, standing and talking:** [The 100STYLE Dataset](https://www.ianxmason.com/100style/) by Ian Mason, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/); changed: put onto our skeleton, set to our pace, looped.
- **Heads and beards:** ten figures wear heads from [MetaHuman](https://www.metahuman.com/) presets by Epic Games, on bodies of our own. Their files are not in this repository.
- **Bodies, hands and long hair:** built on [MakeHuman](https://static.makehumancommunity.org/) assets, CC0.
- **Everything else** in the pictures is modelled, painted and posed by the scripts of this project.

---

<p align="center">
  <em>Move like the crowd. Read the person inside it.</em>
</p>

<sub>The picture at the top is concept art; all others are taken in the running Unreal build. Where each comes from: <a href=".github/readme/ARTWORK.md">ARTWORK.md</a>.</sub>
