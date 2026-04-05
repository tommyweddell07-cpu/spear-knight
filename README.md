# Spear Knight

A platformer I made in C using raylib for my B37VB Praxis assignment at Heriot-Watt University. You climb a big world from the bottom to the top, grab a key from the lava section, and reach the door to win. The main mechanic is a spear lunge — you click anywhere on screen and launch yourself in that direction, which works for crossing gaps, gaining height and killing enemies.

Inspired by Jump King.

---

## Controls

| Input | Action |
|-------|--------|
| A / D or Arrow Keys | Move |
| Space | Jump |
| Space (on a wall) | Wall jump |
| Left Click | Spear lunge toward cursor |
| Left Click (near shop) | Open shop |
| C | Close shop |
| Enter | Confirm / back to menu |
| R | Restart from game over |

---

## How to Compile

Needs GCC and raylib installed at `C:\raylib\`.

```bash
gcc main.c -o spear-knight -I C:\raylib\include -L C:\raylib\lib -lraylib -lopengl32 -lgdi32 -lwinmm
```

Run from the project folder so the textures load:

```bash
./spear-knight
```

---

## Features

- 8 platform types: normal, ice, crumbling, trampoline, sticky, lava, spike, door
- Spear lunge aimed at the mouse cursor — recharges on ground or wall
- Wall sliding and wall jumping
- 7 patrol enemies that drop coins when killed
- Shop with 3 upgrades: Speed Up, Double Lunge, Extra Health
- 2 collectible hats
- Key in the lava pit — need it to unlock the door at the top
- Parallax scrolling background
- 5 game states: Menu, Playing, Shop, Game Over, Win

---

## Video

[Gameplay video](Spear%20Knight%202026-04-05%2016-35-37.mp4)

---

## Files

| File | Description |
|------|-------------|
| `main.c` | All game logic and rendering |
| `game.h` | Structs, enums and constants |
| `spear.png` | Spear sprite (my own pixel art) |
| `FreeKnight_v1/` | Knight spritesheet (CC0) |
| `terraria-background-*.png` | Parallax background |
| `SpearKnightReport.docx.pdf` | Project report |
| `Standard Declaration of Student Authorship...pdf` | Signed authorship statement |

---

## Credits

| Asset / Resource | Source | Licence |
|-----------------|--------|---------|
| raylib | Ramon Santamaria | zlib |
| FreeKnight_v1 spritesheet | Free Game Assets (itch.io) | CC0 |
| Terraria background | Re-Logic / fan art | Student project only |
| spear.png | My own pixel art | — |
| [The ultimate introduction to Raylib](https://www.youtube.com/watch?v=UoAsDlUwjy0) | YouTube tutorial | — |
