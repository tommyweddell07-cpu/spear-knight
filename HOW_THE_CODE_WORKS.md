# Spear Knight — How The Code Works
### A plain-English guide for someone who knows Python but is new to C and raylib

---

## 1. C vs Python — Key Differences

Before reading the code, here's what will trip you up coming from Python:

**You must declare variable types.**
In Python: `x = 5`
In C: `int x = 5;` — you have to say what *type* the variable is (int, float, bool, etc.)

**Every statement ends with a semicolon.**
C doesn't care about indentation like Python does. The semicolon `;` is what ends a line.

**Functions must be declared before they're used.**
At the top of main.c you'll see lines like `void DrawPlayer(Player *p, Camera2D cam);`
These are called *forward declarations* — they tell C "this function exists, I'll define it later."
In Python you don't need this.

**Structs instead of classes.**
C doesn't have classes. Instead it has `struct` — a bundle of variables grouped together.
```c
// This is like a Python dictionary or a simple class with no methods
typedef struct {
    Vector2 pos;   // x/y position
    Vector2 vel;   // x/y velocity
    int hp;        // health points
} Player;
```
You access fields with a dot: `player.hp` or through a pointer with `->`: `p->hp`

**Pointers — the big scary one.**
When you see `Player *p`, that `*` means "a pointer to a Player" — it's an address in memory,
not the Player itself. When a function takes `Player *p` it can modify the original Player.
Without the `*` (pass by value), it gets a copy and changes don't stick.
Think of it like passing a list in Python (reference) vs passing an integer (copy).

You use `&` to get the address of something: `DrawPlayer(&player, camera)` passes the
address of player so DrawPlayer can modify it.

---

## 2. The File Structure

```
main.c   — all the game logic (~900 lines)
game.h   — constants and struct definitions (shared between files)
```

**game.h** is a header file. The `#include "game.h"` at the top of main.c pastes its
contents in — like Python's `import`. It defines:
- Screen size, world size, physics numbers (GRAVITY, JUMP_FORCE, etc.)
- The `Player`, `Platform`, `Coin`, `Hat`, `Enemy`, `Level` structs
- Enums like `PlatformType` (PLAT_NORMAL, PLAT_ICE, PLAT_LAVA, PLAT_DOOR, etc.)
- Enums like `GameState` (STATE_MENU, STATE_PLAYING, STATE_SHOP, STATE_GAME_OVER, STATE_WIN)

---

## 3. Raylib — What It Is and How It Works

Raylib is a C library for making games. It handles:
- Opening a window
- Drawing shapes, textures, and text
- Reading keyboard and mouse input
- Managing a game loop at a fixed frame rate

**Every raylib program follows the same pattern:**

```c
InitWindow(1280, 720, "My Game");   // open a window
SetTargetFPS(60);                   // run at 60 frames per second

while (!WindowShouldClose()) {      // loop until the X button is pressed
    // --- UPDATE (move things, check input) ---
    float dt = GetFrameTime();      // seconds since last frame (~0.016 at 60fps)

    // --- DRAW ---
    BeginDrawing();
        ClearBackground(BLACK);
        DrawRectangle(100, 100, 50, 50, RED);   // draw a red box
    EndDrawing();
}

CloseWindow();
```

Everything you draw goes between `BeginDrawing()` and `EndDrawing()`.
You clear the screen first each frame with `ClearBackground()`, then draw everything fresh.

**Key raylib functions used in this game:**

| Function | What it does |
|---|---|
| `DrawRectangle(x, y, w, h, color)` | Draw a filled rectangle |
| `DrawRectanglePro(rect, origin, rotation, color)` | Draw a rotated rectangle |
| `DrawText(text, x, y, size, color)` | Draw text on screen |
| `DrawLine(x1,y1, x2,y2, color)` | Draw a line |
| `DrawLineEx(start, end, thickness, color)` | Draw a thick line |
| `DrawCircle(x, y, radius, color)` | Draw a filled circle |
| `DrawCircleV(center, radius, color)` | Same but takes a Vector2 |
| `IsKeyDown(KEY_A)` | Returns true while A is held |
| `IsKeyPressed(KEY_SPACE)` | Returns true only on the frame Space is first pressed |
| `IsMouseButtonPressed(MOUSE_LEFT_BUTTON)` | Mouse click (one frame only) |
| `GetMousePosition()` | Returns mouse position on screen as Vector2 |
| `GetScreenToWorld2D(pos, camera)` | Converts screen position to world position (needed because camera moves) |
| `GetFrameTime()` | Seconds since last frame |
| `LoadTexture("file.png")` | Load an image from disk into GPU memory |
| `DrawTexturePro(tex, src, dst, origin, rotation, tint)` | Draw a texture, cropped, scaled, and rotated |
| `UnloadTexture(tex)` | Free the texture from memory when done |
| `CheckCollisionRecs(rect1, rect2)` | Returns true if two rectangles overlap |

**Vector2** is a raylib type that holds x and y:
```c
Vector2 pos = { 100.0f, 200.0f };
pos.x = 150.0f;
```

**Rectangle** holds x, y, width, height:
```c
Rectangle r = { 10, 20, 100, 50 };  // x=10, y=20, width=100, height=50
```

---

## 4. The Camera System

The world in this game is 4000×4000 pixels. The screen is 1280×720.
The camera decides which part of the world you're looking at.

```c
Camera2D camera;
camera.offset = (Vector2){ 640, 360 };  // screen centre
camera.zoom   = 1.0f;                   // no zoom
```

Everything drawn between `BeginMode2D(camera)` and `EndMode2D()` is drawn
in world space — the camera automatically shifts everything so the right part of
the world appears on screen.

```c
BeginMode2D(camera);
    DrawLevel(&level);    // drawn in world coords — camera handles the offset
    DrawPlayer(&player, camera);
EndMode2D();
DrawHUD(&player);         // drawn in screen coords — no camera effect
```

The `FollowCamera` function smoothly moves the camera toward the player each frame:
```c
cam->target.x += (playerX - cam->target.x) * CAM_LERP * dt;
```
This is called *lerping* (linear interpolation) — instead of snapping to the player
instantly, it moves a percentage of the remaining distance each frame, giving a
smooth follow effect.

---

## 5. The Game Loop and State Machine

The game has 5 states:
```
STATE_MENU → STATE_PLAYING → STATE_SHOP (overlay)
                           → STATE_GAME_OVER → STATE_MENU
                           → STATE_WIN       → STATE_MENU
```

`STATE_WIN` is triggered when the player lands on the boss door platform (`PLAT_DOOR`)
while carrying the key. `level.wonGame` is set to true inside `UpdateLevel`, and the
main loop detects it and switches state.

The main while loop runs every frame and checks which state you're in:
```c
while (!WindowShouldClose()) {
    float dt = GetFrameTime();

    switch (state) {
        case STATE_PLAYING:
            UpdatePlayer(&player, &level, dt, camera);
            UpdateLevel(&level, &player, dt);   // also updates enemies + checks win
            FollowCamera(&camera, &player, dt);
            if (level.wonGame) state = STATE_WIN;
            break;
        // ... other states
    }

    BeginDrawing();
    switch (state) {
        case STATE_PLAYING:
            DrawBackground(camera);
            BeginMode2D(camera);
                DrawLevel(&level, &player);    // draws platforms, enemies, key, coins
                DrawPlayer(&player, camera);
            EndMode2D();
            DrawHUD(&player);
            break;
        // ... other states
    }
    EndDrawing();
}
```

Separating update and draw is standard game dev practice — update all the logic
first, then draw the result.

---

## 6. Physics — How the Player Moves

All movement uses the same basic physics every frame:

```c
// Apply gravity (pulls the player down)
player.vel.y += GRAVITY * dt;   // GRAVITY = 900 units/sec²

// Apply velocity to position
player.pos.x += player.vel.x * dt;
player.pos.y += player.vel.y * dt;
```

Multiplying by `dt` (delta time, seconds per frame) makes movement frame-rate
independent — the game runs at the same speed whether you get 30fps or 60fps.

**Jumping:**
```c
if (IsKeyPressed(KEY_SPACE) && player.onGround) {
    player.vel.y = JUMP_FORCE;  // JUMP_FORCE = -500 (negative = upward, y goes down)
}
```

**Horizontal movement:**
```c
if (IsKeyDown(KEY_RIGHT)) {
    player.vel.x = PLAYER_SPEED * player.speedMult;
} else {
    player.vel.x = 0;  // instant stop on normal platforms
}
```

**Ice platforms** don't stop instantly — they use gradual deceleration (ICE_DECEL = 0.994):
```c
player.vel.x = player.vel.x * ICE_DECEL;  // 99.4% of speed kept each frame
```

**Wall sliding** caps downward speed when touching a wall:
```c
if (player.onWall && player.vel.y > WALL_SLIDE_SPEED) {
    player.vel.y = WALL_SLIDE_SPEED;  // slow fall
}
```

---

## 7. The Spear Lunge

When you left-click, the game:
1. Gets the mouse position in world coordinates
2. Calculates a direction vector from player to mouse
3. Normalises it (makes it length 1.0 so diagonal and straight lunges are equal speed)
4. Applies that as a velocity boost

```c
Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), cam);
float dx = mouse.x - playerCentreX;
float dy = mouse.y - playerCentreY;
float len = sqrtf(dx*dx + dy*dy);      // distance (Pythagoras)
player.lungeDir.x = dx / len;          // normalise: make it length 1
player.lungeDir.y = dy / len;
player.vel.x = player.lungeDir.x * LUNGE_FORCE;
player.vel.y = player.lungeDir.y * LUNGE_FORCE * 0.76f;
player.isLunging = true;
player.lungeTimer = LUNGE_DURATION;    // 0.19 seconds
```

The 0.76f on the Y axis slightly reduces vertical lunge power to make it feel better.
The lunge only recharges when you land on the ground or touch a wall.

**Drawing the spear PNG:**
`DrawTexturePro` takes 6 arguments:
```c
DrawTexturePro(
    gSpearTex,              // the texture to draw
    (Rectangle){0,0,360,360}, // source rect — which part of the image (all of it)
    (Rectangle){cx,cy,90,90}, // destination rect — where on screen, what size
    (Vector2){78, 78},      // origin — the pivot point within the dst rect (the handle end)
    angle,                  // rotation in degrees
    WHITE                   // tint (WHITE = no tint, draw normally)
);
```
The angle comes from `atan2f(lungeDir.y, lungeDir.x) * RAD2DEG + 135.0f`.
The +135 corrects for the fact that the spear PNG is drawn diagonally (tip at top-left)
rather than pointing straight right.

---

## 8. Collision Detection

After moving the player each frame, `ResolveCollision` checks every platform:

```c
// AABB = Axis-Aligned Bounding Box — just a rectangle collision check
if (CheckCollisionRecs(playerRect, platform.rect)) {
    // work out how much overlap there is in each direction
    // push the player out in whichever direction has the least overlap
}
```

This is called *AABB collision resolution*. The player is treated as a rectangle,
platforms are rectangles, and the code pushes the player out of any overlaps.

Different platform types do different things on collision:
- **LAVA** — deal damage, bounce upward
- **SPIKE** — set HP to 0 (instant kill)
- **TRAMPOLINE** — apply a large upward velocity (-820 units/sec)
- **ICE** — let the player slide (handled in movement code)
- **CRUMBLING** — start a timer; platform breaks after 1.5 seconds
- **DOOR** — solid like normal; triggers win condition if player has the key (checked in `UpdateLevel`)

---

## 9. The Level and Platforms

`InitLevel` sets up the world by calling `AddPlatform` for each platform:

```c
void AddPlatform(Level *l, float x, float y, float w, float h, PlatformType t) {
    l->platforms[l->platformCount].rect = (Rectangle){ x, y, w, h };
    l->platforms[l->platformCount].type = t;
    l->platforms[l->platformCount].active = true;
    l->platformCount++;
}
```

Platforms are stored in an array inside the `Level` struct — up to 80 of them.
Each frame, `DrawLevel` loops through all platforms and draws them using the
colour for their type (green = normal, blue = ice, orange = lava, etc.).

---

## 10. The Background and Parallax

The Terraria background PNG is drawn in screen space (outside BeginMode2D) so
it doesn't move with the world camera. Instead it shifts slightly based on camera
position to create a parallax effect (background moves slower than the world):

```c
// How far along the world the camera is, as a 0-to-1 value
float progress = (cam.target.x - SCREEN_WIDTH/2) / (WORLD_WIDTH - SCREEN_WIDTH);

// Shift the background by 30% of how far the camera has moved
float offX = -progress * maxShift * 0.3f;

DrawTextureEx(gBgTex, (Vector2){offX, 0}, 0.0f, scale, WHITE);
```

---

## 11. The Knight Sprite

The knight comes from the FreeKnight asset pack. The spritesheet (`_Idle.png`)
has 10 frames side by side, each 120×80 pixels. We draw just the first frame:

```c
Rectangle src = { 0, 0, 120, 80 };    // first frame from the sheet
Rectangle dst = { drawX, drawY, 240, 160 };  // scaled up 2× on screen
DrawTexturePro(gKnightTex, src, dst, (Vector2){0,0}, 0.0f, WHITE);
```

To flip the knight left when facing left, we negate the source width:
```c
float srcW = facingRight ? 120.0f : -120.0f;  // negative width = horizontal flip
Rectangle src = { 0, 0, srcW, 80 };
```

This is a raylib trick — a negative source width mirrors the texture horizontally.

---

## 12. The Shop

The shop is a physical rectangle in the world near the spawn point. When the
player overlaps it and clicks, the game switches to `STATE_SHOP` and draws an
overlay UI panel on top of the frozen game world.

Upgrades are stored in the Player struct and affect gameplay:
- `player.speedMult` — multiplied against PLAYER_SPEED in movement code
- `player.maxLunges` — how many lunges before needing to recharge
- `player.maxHp` — maximum health
- `player.hasShield` — damage reduction flag

---

## 13. The Enemy System

Enemies are stored in the `Level` struct as an array of `Enemy` structs (up to 20).
Each enemy has a patrol range and moves back and forth:

```c
typedef struct {
    Vector2 pos;
    float   patrolLeft;   // x boundary — enemy turns around here
    float   patrolRight;  // x boundary — enemy turns around here
    float   dir;          // +1.0 = moving right, -1.0 = moving left
    bool    active;
    bool    dying;        // true while flashing before dropping a coin
    float   dyingTimer;
} Enemy;
```

Every frame in `UpdateLevel`, each active enemy:
1. Moves at `ENEMY_SPEED` in the current direction
2. Flips direction when it hits a patrol boundary
3. Is checked against the player hitbox — if the player is **lunging** and their
   rectangle overlaps the enemy, the enemy starts dying

```c
if (p->isLunging) {
    Rectangle er = { e->pos.x, e->pos.y, ENEMY_W, ENEMY_H };
    if (CheckCollisionRecs(playerRect, er)) {
        e->dying = true;
        e->dyingTimer = ENEMY_DIE_TIME;   // 0.45 seconds of flashing
    }
}
```

When `dyingTimer` reaches zero, the enemy is deactivated and a coin is dropped
at its position using `AddCoin`.

---

## 14. The Key and Door Win Condition

The key is a collectible item placed above the "key platform" in the lava section.
Its position is stored in `level.keyPos` and collected with a simple circle overlap:

```c
if (level->keyActive) {
    Rectangle kr = { level->keyPos.x - 12, level->keyPos.y - 12, 24, 24 };
    if (CheckCollisionRecs(playerRect, kr)) {
        level->keyActive = false;
        p->hasKey = true;
    }
}
```

The boss door at the top of the map is a `PLAT_DOOR` platform — it behaves like
a solid platform for physics (the player can land on it), but `UpdateLevel` checks
every frame:

```c
if (p->hasKey && p->standingPlatIdx >= 0) {
    if (level->platforms[p->standingPlatIdx].type == PLAT_DOOR)
        level->wonGame = true;   // picked up by the main loop → STATE_WIN
}
```

The door draws differently depending on whether the player has the key — locked
shows a grey portcullis with a keyhole icon; unlocked glows gold and shows "ENTER".

---

## Where To Start Reading

If you want to understand the code top to bottom, read in this order:

1. **game.h** — understand the structs and constants first
2. **`InitPlayer`** — see all the player variables and their starting values
3. **`InitLevel`** — see how the world is built with `AddPlatform`, `AddEnemy`, etc.
4. **`UpdatePlayer`** — the heart of the game; movement, jumping, lunging
5. **`ResolveCollision`** — how platforms stop the player and coins are collected
6. **`UpdateLevel`** — enemy patrol, key pickup, win condition
7. **`DrawPlayer`** — how the knight and spear are drawn
8. **`DrawLevel`** — how each platform type is drawn with distinct visuals
9. **`main` game loop** — how everything is tied together each frame

The raylib cheatsheet at `raylib.com/cheatsheet` is extremely useful — one page
with every function listed.
