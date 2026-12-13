# Hack Menu (Geode mod for Geometry Dash 2.2091)

A small in-game cheat menu built on **Geode v6** for **Geometry Dash 2.2091**.

| Feature | What it does |
| --- | --- |
| **Noclip** | Survive hazards. The game's own anti-cheat spike is left untouched. |
| **Noclip Accuracy** | Percentage of frames you did not need saving. |
| **Hitboxes** | Draws the game’s hitboxes outside the editor. |
| **StartPos Switcher** | Cycle start positions with Q / E or on-screen arrows. |
| **Speedhack** | 0.10x - 3.00x, applied only inside a level. |
| **Unlock All Icons & Colors** | Every icon and color becomes selectable in the icon kit. |
| **Cheat HUD** | Small red note in the corner while a cheat is active. |
| **Safe Mode (always on)** | Cheated attempts never save a best %, and cheated completions are treated as test-mode completions. |

**Opening the menu:** `Tab` (rebindable in the mod's settings), the green **HM** button on the main menu, or the **HM** button on the pause menu.

## Before you build: change the mod ID

In `mod.json`, change `"id": "yourname.hack-menu"` and `"developer"` to your own name (lowercase letters, numbers, `-` and `_`).

## Build option A: GitHub Actions (no setup on your PC)

1. Create a new GitHub repository and push this folder to it.
2. Open the **Actions** tab and run **Build Geode Mod** (it also runs on every push).
3. Download the **Build Output** artifact. It contains `yourname.hack-menu.geode`.
4. Put the `.geode` file in `Geometry Dash/geode/mods/` and restart the game.

The workflow builds Windows, macOS, iOS and Android (32/64-bit) in one go.

## Build option B: locally with the Geode CLI

1. Install the [Geode CLI](https://docs.geode-sdk.org/getting-started/geode-cli) and set up the SDK: `geode sdk install` (or `geode sdk update`). You need **SDK v6.0.0 or newer** for 2.2091.
2. Install the toolchain for your platform (Visual Studio 2022 "Desktop development with C++" on Windows, Xcode on macOS).
3. In this folder run:
   ```
   geode build
   ```
4. The `.geode` file ends up in `build/`. Copy it to `Geometry Dash/geode/mods/`, or use `geode package install <file>`.

## Adding your own toggle

1. Add a field to `hm::State` in `src/State.hpp` (and to `load()` / `save()` in `State.cpp`).
2. Add one `addToggle(...)` line and a tiny `onYourThing` callback in `src/HackMenu.cpp` (copy `onNoclip`).
3. Hook whatever game function you need in `src/main.cpp`.
4. If your feature changes gameplay, include it in `hm::cheating()` so Safe Mode covers it.

## Notes

- Targets Geode **6.0.0+** / GD **2.2091** only. It will not load on 2.2081 / Geode 5.
- Safe Mode exists so cheats don't end up on your save or on leaderboards. Please keep it that way.
- Function signatures were checked against the `geode-sdk/bindings` 2.2091 definitions.
