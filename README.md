# Spear Knight

A vertical platformer built in C using [raylib](https://www.raylib.com/). Climb a 4000×4000 world from the bottom to the top, collect a key from the lava pit, and reach the door to win. The central mechanic is a directional **spear lunge** — aim at the mouse cursor and hurl yourself to cross gaps, reach height, and kill enemies.

Inspired by *Jump King*. Written entirely in C as a B37VB Praxis assignment at Heriot-Watt University.

---

## Controls

| Input | Action |
|-------|--------|
| `A` / `D` or Arrow Keys | Move left / right |
| `Space` | Jump |
| `Space` (while touching a wall) | Wall-jump |
| `Left Click` | Spear lunge toward mouse cursor |
| `Left Click` (near shop) | Enter the Traveller's Shop |
| `C` | Close shop |
| `Enter` | Confirm / return to menu |
| `R` | Restart (from game-over screen) |

---

## How to Compile

Requires GCC and [raylib](https://www.raylib.com/) installed at `C:\raylib\`.

```bash
gcc main.c -o spear-knight -I C:\raylib\include -L C:\raylib\lib -lraylib -lopengl32 -lgdi32 -lwinmm
```

## How to Run

Run from the project folder so textures load correctly:

```bash
./spear-knight
```

---

## Features

- 8 platform types: normal, ice, crumbling, trampoline, sticky, lava, spike, door
- Spear lunge mechanic — aim with mouse, recharges on ground/wall contact
- Wall-sliding and wall-jumping
- 7 patrol enemies — killed by lunging into them, drop coins on death
- Shop with 3 upgrades: Speed Up, Double Lunge, Extra Health
- 2 collectible hats (cosmetic)
- Key collectible in the lava pit — required to unlock the door
- Parallax scrolling background
- 5 game states: Menu, Playing, Shop, Game Over, Win

---

## Files

| File | Description |
|------|-------------|
| `main.c` | All game logic and rendering |
| `game.h` | Structs, enums, and constants |
| `spear.png` | Spear weapon sprite (original pixel art) |
| `FreeKnight_v1/` | Knight character spritesheet (CC0) |
| `terraria-background-*.png` | Parallax background image |
| `map_preview.html` | Interactive map visualiser |
| `report.html` | Project report (open in browser, print to PDF) |

---

## Third-Party Credits

| Asset | Source | Licence |
|-------|--------|---------|
| raylib | Ramon Santamaria | zlib |
| FreeKnight_v1 spritesheet | Free Game Assets (itch.io) | CC0 |
| Terraria background | Re-Logic / community | Fan use only (student project) |
