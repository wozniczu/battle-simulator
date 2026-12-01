# Battle Simulator

[![CI](https://github.com/wozniczu/battle-simulator/actions/workflows/ci.yml/badge.svg)](https://github.com/wozniczu/battle-simulator/actions/workflows/ci.yml)

A real-time battle simulator in C++17 with SFML 3. Two armies of infantry, archers and
cavalry fight on their own until one side is wiped out.

| Army setup | Battle |
|---|---|
| ![Setup screen](docs/menu.png) | ![Battle in progress](docs/battle.png) |

## Building

Requirements: a C++17 compiler, CMake 3.28+ and Git. SFML and GoogleTest are downloaded
automatically.

```sh
cmake -S . -B build
cmake --build build --config Release
```

Run the tests with `ctest --test-dir build -C Release`.

## Running

```sh
build/bin/Release/battle_simulator     # the game (build/bin/battle_simulator on Linux)
build/bin/Release/battle_cli           # the same battle in the console, without a window
```

In the game, pick the army sizes with the sliders and press **DO BITWY!** ("To battle!").
Escape returns to the menu.

## Game rules

| Unit     | HP | Damage | Range | Attacks/s | Hit chance | Defense | Speed (px/tick) |
|----------|---:|-------:|------:|----------:|-----------:|--------:|----------------:|
| Infantry | 70 |     15 |    25 |       2.0 |       85 % |    20 % |             0.8 |
| Archer   | 50 |     10 |   300 |       1.0 |       95 % |    10 % |             0.7 |
| Cavalry  | 80 |     30 |    35 |       1.8 |       95 % |    10 % |             2.0 |

- **Infantry** gets +5 % defense for every allied infantryman within 20 px (up to
  +30 %) and keeps close to its formation while advancing.
- **Archers** keep between 50 % and 80 % of their range from the nearest enemy and shoot
  arrows (20 px/tick) that hit the first enemy within 20 px.
- **Cavalry** charges 300 px past an enemy closer than 300 px (3 px/tick, then a 3 s
  cooldown) and circles its target at 150 px while fighting in melee.
- Damage taken = damage × (1 − defense). Units cannot overlap (collision radius 10 px)
  and stay inside the arena.
