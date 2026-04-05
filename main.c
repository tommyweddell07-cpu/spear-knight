// main.c — Spear Knight
// Tommy Skirving — Heriot-Watt University B37VB Praxis Programming
//
// A Jump King-inspired platformer. Climb to the top of the map and fight the boss.
// The camera follows the player smoothly, revealing the map as you climb.
//
// Controls:
//   A / D or Arrow Keys  — Move
//   Space                — Jump  (also wall-jump wh

#include "raylib.h"
#include "game.h"
#include <stdio.h>
#include <math.h>

// ── Textures (loaded once, used everywhere) ───────────────────────────────────
static Texture2D gBgTex;
static Texture2D gKnightTex;
static Texture2D gSpearTex;

// ── Spritesheet layout for FreeKnight _Idle.png ───────────────────────────────
#define KNIGHT_FRAME_W    120
#define KNIGHT_FRAME_H     80
#define KNIGHT_IDLE_ROW     0   // single row sheet, always row 0
#define KNIGHT_IDLE_FRAMES 10

// ── Forward declarations ─────────────────────────────────────────────────────

void InitPlayer(Player *p);
void UpdatePlayer(Player *p, Level *level, float dt, Camera2D cam);
void ResolveCollision(Player *p, Level *level);
void DrawPlayer(Player *p, Camera2D cam);

void AddPlatform(Level *l, float x, float y, float w, float h, PlatformType t);
void AddCoin(Level *l, float x, float y);
void AddHat(Level *l, float x, float y, HatType t);
void AddEnemy(Level *l, float x, float y, float left, float right);
void InitLevel(Level *level);
void UpdateLevel(Level *level, Player *p, float dt);
void DrawLevel(Level *level, Player *p);
void DrawEnemies(Level *level);

void FollowCamera(Camera2D *cam, Player *p, float dt);
void DrawBackground(Camera2D cam);
void DrawHUD(Player *p);
void DrawMenu(void);
void DrawShop(Player *p, bool *open);
void DrawGameOver(int coins, int best);
void DrawWin(void);

// ── Global high score ────────────────────────────────────────────────────────
static int highCoins = 0;

// ── Main ─────────────────────────────────────────────────────────────────────

int main(void) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, TITLE);
    SetTargetFPS(TARGET_FPS);

    GameState state    = STATE_MENU;
    Player    player;
    Level     level;
    bool      shopOpen = false;

    // Camera centred on screen, no rotation, default zoom
    Camera2D camera  = { 0 };
    camera.offset    = (Vector2){ SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f };
    camera.zoom      = 1.0f;

    gBgTex     = LoadTexture("terraria-background-art-appreciation-post-v0-muu1y463jwp71.png");
    gKnightTex = LoadTexture("FreeKnight_v1/Colour1/Outline/120x80_PNGSheets/_Idle.png");
    gSpearTex  = LoadTexture("spear.png");

    InitPlayer(&player);
    InitLevel(&level);
    camera.target = (Vector2){ player.pos.x + PLAYER_W / 2.0f,
                               player.pos.y + PLAYER_H / 2.0f };

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // ── Update ───────────────────────────────────────────────────────────
        switch (state) {

            case STATE_MENU:
                if (IsKeyPressed(KEY_ENTER)) {
                    InitPlayer(&player);
                    InitLevel(&level);
                    camera.target = (Vector2){ player.pos.x, player.pos.y };
                    state = STATE_PLAYING;
                }
                break;

            case STATE_PLAYING: {
                // Check if player is overlapping the shop and clicks it
                Rectangle pr = { player.pos.x, player.pos.y, PLAYER_W, PLAYER_H };
                if (CheckCollisionRecs(pr, level.shopRect) &&
                    IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    shopOpen = true;
                    state    = STATE_SHOP;
                    break;
                }

                UpdatePlayer(&player, &level, dt, camera);
                UpdateLevel(&level, &player, dt);
                FollowCamera(&camera, &player, dt);

                // Win condition — player stands on the door platform with the key
                if (level.wonGame) {
                    state = STATE_WIN;
                    break;
                }

                // Death from hp loss (lava/spikes)
                if (player.hp <= 0) {
                    if (player.coins > highCoins) highCoins = player.coins;
                    state = STATE_GAME_OVER;
                    break;
                }

                // Fell off the bottom of the world
                if (player.pos.y > WORLD_HEIGHT + 200) {
                    player.hp--;
                    if (player.hp <= 0) {
                        if (player.coins > highCoins) highCoins = player.coins;
                        state = STATE_GAME_OVER;
                    } else {
                        // Respawn — keep coins and upgrades
                        int   sc = player.coins;
                        int   sh = player.hp;
                        int   sm = player.maxHp;
                        float ss = player.speedMult;
                        float sd = player.damageMult;
                        int   sl = player.maxLunges;
                        InitPlayer(&player);
                        player.coins      = sc;
                        player.hp         = sh;
                        player.maxHp      = sm;
                        player.speedMult  = ss;
                        player.damageMult = sd;
                        player.maxLunges  = sl;
                    }
                }
                break;
            }

            case STATE_SHOP:
                if (IsKeyPressed(KEY_C)) {
                    shopOpen = false;
                    state    = STATE_PLAYING;
                }
                break;

            case STATE_GAME_OVER:
                if (IsKeyPressed(KEY_ENTER)) state = STATE_MENU;
                if (IsKeyPressed(KEY_R)) {
                    InitPlayer(&player);
                    InitLevel(&level);
                    camera.target = (Vector2){ player.pos.x, player.pos.y };
                    state = STATE_PLAYING;
                }
                break;

            case STATE_WIN:
                if (IsKeyPressed(KEY_ENTER)) state = STATE_MENU;
                break;
        }

        // ── Draw ─────────────────────────────────────────────────────────────
        BeginDrawing();

        switch (state) {

            case STATE_MENU:
                DrawMenu();
                break;

            case STATE_PLAYING:
                DrawBackground(camera);
                BeginMode2D(camera);
                    DrawLevel(&level, &player);
                    DrawPlayer(&player, camera);
                EndMode2D();
                DrawHUD(&player);
                // Show shop prompt when nearby
                {
                    Rectangle pr2 = { player.pos.x, player.pos.y, PLAYER_W, PLAYER_H };
                    if (CheckCollisionRecs(pr2, level.shopRect))
                        DrawText("Click to enter shop",
                                 SCREEN_WIDTH/2 - MeasureText("Click to enter shop", 22)/2,
                                 SCREEN_HEIGHT - 55, 22, YELLOW);
                }
                // Show key hint when nearby lava
                if (level.keyActive) {
                    float dx = player.pos.x - level.keyPos.x;
                    float dy = player.pos.y - level.keyPos.y;
                    if (dx*dx + dy*dy < 200.0f*200.0f)
                        DrawText("KEY", SCREEN_WIDTH/2 - 20, SCREEN_HEIGHT - 55, 22, GOLD);
                }
                if (player.hasKey) {
                    const char *km = "KEY  [find the door at the top]";
                    DrawText(km, SCREEN_WIDTH/2 - MeasureText(km, 18)/2, SCREEN_HEIGHT - 55, 18, GOLD);
                }
                break;

            case STATE_SHOP:
                // Draw game world behind the shop overlay
                DrawBackground(camera);
                BeginMode2D(camera);
                    DrawLevel(&level, &player);
                    DrawPlayer(&player, camera);
                EndMode2D();
                DrawShop(&player, &shopOpen);
                if (!shopOpen) state = STATE_PLAYING;
                break;

            case STATE_GAME_OVER:
                DrawGameOver(player.coins, highCoins);
                break;

            case STATE_WIN:
                DrawWin();
                break;
        }

        EndDrawing();
    }

    UnloadTexture(gBgTex);
    UnloadTexture(gKnightTex);
    UnloadTexture(gSpearTex);
    CloseWindow();
    return 0;
}

// ── Camera ───────────────────────────────────────────────────────────────────

void FollowCamera(Camera2D *cam, Player *p, float dt) {
    float tx = p->pos.x + PLAYER_W / 2.0f;
    float ty = p->pos.y + PLAYER_H / 2.0f;

    // Smooth lerp toward player centre
    cam->target.x += (tx - cam->target.x) * CAM_LERP * dt;
    cam->target.y += (ty - cam->target.y) * CAM_LERP * dt;

    // Clamp so world edges are never shown
    float hw = SCREEN_WIDTH  / 2.0f;
    float hh = SCREEN_HEIGHT / 2.0f;
    if (cam->target.x < hw)                   cam->target.x = hw;
    if (cam->target.x > WORLD_WIDTH  - hw)    cam->target.x = WORLD_WIDTH  - hw;
    if (cam->target.y < hh)                   cam->target.y = hh;
    if (cam->target.y > WORLD_HEIGHT - hh)    cam->target.y = WORLD_HEIGHT - hh;
}

// ── Background ───────────────────────────────────────────────────────────────

void DrawBackground(Camera2D cam) {
    if (gBgTex.id == 0) {
        // Fallback solid colour if texture failed to load
        ClearBackground((Color){ 20, 12, 40, 255 });
        return;
    }

    ClearBackground(BLACK);

    // Scale texture to fill screen height
    float scale   = (float)SCREEN_HEIGHT / (float)gBgTex.height;
    float scaledW = (float)gBgTex.width * scale;

    // Parallax: map how far along the world the camera is (0..1)
    // and shift the background at 30% of that speed
    float progress = (cam.target.x - SCREEN_WIDTH  / 2.0f) /
                     (float)(WORLD_WIDTH - SCREEN_WIDTH);
    if (progress < 0.0f) progress = 0.0f;
    if (progress > 1.0f) progress = 1.0f;

    float maxShift = scaledW - SCREEN_WIDTH;
    if (maxShift < 0.0f) maxShift = 0.0f;
    float offX = -progress * maxShift * 0.3f;

    DrawTextureEx(gBgTex, (Vector2){ offX, 0.0f }, 0.0f, scale, WHITE);

    // Fill any gap on the right if texture doesn't cover full width
    if (offX + scaledW < (float)SCREEN_WIDTH)
        DrawRectangle((int)(offX + scaledW), 0, SCREEN_WIDTH, SCREEN_HEIGHT,
                      (Color){ 20, 12, 40, 255 });
}

// ── Player ───────────────────────────────────────────────────────────────────

void InitPlayer(Player *p) {
    p->pos             = (Vector2){ 1950, 3062 };  // on spawn ceiling next to shop
    p->vel             = (Vector2){ 0, 0 };
    p->onGround        = false;
    p->onWall          = false;
    p->wallDir         = 0;
    p->standingPlatIdx = -1;
    p->isLunging       = false;
    p->lungeTimer      = 0.0f;
    p->lungeDir        = (Vector2){ 1, 0 };
    p->facingRight     = true;
    p->hp              = PLAYER_MAX_HP;
    p->maxHp           = PLAYER_MAX_HP;
    p->coins           = 0;
    p->invincibleTimer = 0.0f;
    p->speedMult       = 1.0f;
    p->damageMult      = 1.0f;
    p->maxLunges       = 1;
    p->lungesLeft      = 1;
    p->equippedHat     = HAT_NONE;
    for (int i = 0; i < HAT_COUNT; i++) p->hatsOwned[i] = false;
    p->hasKey          = false;
}

void UpdatePlayer(Player *p, Level *level, float dt, Camera2D cam) {

    // ── Horizontal movement (disabled during lunge) ──────────────────────────
    if (!p->isLunging) {
        float spd = PLAYER_SPEED * p->speedMult;

        bool onIce = (p->standingPlatIdx >= 0 &&
                      level->platforms[p->standingPlatIdx].type == PLAT_ICE);

        if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) {
            if (onIce) {
                p->vel.x -= spd * ICE_ACCEL * dt;   // gradual build-up on ice
                if (p->vel.x < -spd) p->vel.x = -spd;
            } else {
                p->vel.x = -spd;
            }
            p->facingRight = false;
        } else if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) {
            if (onIce) {
                p->vel.x += spd * ICE_ACCEL * dt;   // gradual build-up on ice
                if (p->vel.x > spd) p->vel.x = spd;
            } else {
                p->vel.x = spd;
            }
            p->facingRight = true;
        } else {
            // On ice the player keeps sliding; on normal ground stop instantly
            p->vel.x = onIce ? p->vel.x * ICE_DECEL : 0.0f;
        }
    }

    // ── Jump ─────────────────────────────────────────────────────────────────
    if (IsKeyPressed(KEY_SPACE) && p->onGround) {
        p->vel.y    = JUMP_FORCE;
        p->onGround = false;
    }

    // ── Wall jump (press space while sliding a wall) ──────────────────────────
    if (IsKeyPressed(KEY_SPACE) && p->onWall && !p->onGround) {
        p->vel.y  = JUMP_FORCE * 0.9f;
        p->vel.x  = -p->wallDir * PLAYER_SPEED * 1.5f;
        p->onWall = false;
    }

    // ── Spear lunge — aimed at mouse cursor ──────────────────────────────────
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && p->lungesLeft > 0) {
        // Convert mouse screen position to world position
        Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), cam);
        float cx = p->pos.x + PLAYER_W / 2.0f;
        float cy = p->pos.y + PLAYER_H / 2.0f;
        float dx = mouse.x - cx;
        float dy = mouse.y - cy;
        float len = sqrtf(dx * dx + dy * dy);

        if (len > 5.0f) {
            p->lungeDir.x = dx / len;
            p->lungeDir.y = dy / len;
            p->vel.x      = p->lungeDir.x * LUNGE_FORCE;
            p->vel.y      = p->lungeDir.y * LUNGE_FORCE * 0.76f;
            p->isLunging  = true;
            p->lungeTimer = LUNGE_DURATION;
            p->lungesLeft--;
            if (p->lungeDir.x > 0) p->facingRight = true;
            if (p->lungeDir.x < 0) p->facingRight = false;
        }
    }

    // ── Lunge timer countdown ────────────────────────────────────────────────
    if (p->isLunging) {
        p->lungeTimer -= dt;
        if (p->lungeTimer <= 0.0f) {
            p->isLunging = false;
            if (!p->onGround) p->vel.x *= 0.4f;  // bleed off speed in air
        }
    }

    // ── Gravity / wall slide ─────────────────────────────────────────────────
    if (p->onWall && !p->onGround && p->vel.y > 0.0f) {
        // Sliding down a wall — cap downward speed
        p->vel.y += GRAVITY * dt;
        if (p->vel.y > WALL_SLIDE_SPEED) p->vel.y = WALL_SLIDE_SPEED;
    } else {
        p->vel.y += GRAVITY * dt;
    }

    // ── Apply velocity ───────────────────────────────────────────────────────
    p->pos.x += p->vel.x * dt;
    p->pos.y += p->vel.y * dt;

    // ── Resolve collisions ───────────────────────────────────────────────────
    p->onGround        = false;
    p->onWall          = false;
    p->wallDir         = 0;
    p->standingPlatIdx = -1;
    ResolveCollision(p, level);

    // ── Recharge lunge on ground or wall ─────────────────────────────────────
    if ((p->onGround || p->onWall) && p->lungesLeft < p->maxLunges)
        p->lungesLeft = p->maxLunges;

    // ── Invincibility countdown ───────────────────────────────────────────────
    if (p->invincibleTimer > 0.0f) p->invincibleTimer -= dt;

    // ── Hard world boundaries (left/right) ───────────────────────────────────
    if (p->pos.x < 0)                        { p->pos.x = 0;                    p->vel.x = 0; }
    if (p->pos.x + PLAYER_W > WORLD_WIDTH)   { p->pos.x = WORLD_WIDTH - PLAYER_W; p->vel.x = 0; }
}

// Pushes the player out of any platform they overlap and applies platform effects
void ResolveCollision(Player *p, Level *level) {
    Rectangle pr = { p->pos.x, p->pos.y, PLAYER_W, PLAYER_H };

    for (int i = 0; i < level->platformCount; i++) {
        Platform *pl = &level->platforms[i];
        if (!pl->active || pl->broken) continue;
        if (!CheckCollisionRecs(pr, pl->rect)) continue;

        // ── Lava — bounce and damage ─────────────────────────────────────────
        if (pl->type == PLAT_LAVA) {
            if (p->invincibleTimer <= 0.0f) {
                p->hp--;
                p->invincibleTimer = INVINCIBLE_DUR;
            }
            p->vel.y = JUMP_FORCE * 0.8f;
            continue;
        }

        // ── Spikes — instant kill ─────────────────────────────────────────────
        if (pl->type == PLAT_SPIKE) {
            p->hp = 0;
            continue;
        }

        // Calculate overlap on each side
        float oLeft  = (pr.x + pr.width)           - pl->rect.x;
        float oRight = (pl->rect.x + pl->rect.width) - pr.x;
        float oTop   = (pr.y + pr.height)           - pl->rect.y;
        float oBot   = (pl->rect.y + pl->rect.height) - pr.y;

        float minH = (oLeft  < oRight) ? oLeft  : oRight;
        float minV = (oTop   < oBot  ) ? oTop   : oBot;

        if (minV <= minH) {
            // ── Vertical collision ────────────────────────────────────────────
            if (oTop < oBot) {
                // Landed on top of platform
                p->pos.y           = pl->rect.y - PLAYER_H;
                p->onGround        = true;
                p->standingPlatIdx = i;

                if (pl->type == PLAT_TRAMPOLINE) {
                    // Bigger bounce if falling fast
                    float force = (p->vel.y > 300.0f) ? TRAMPOLINE_FORCE * 1.2f
                                                      : TRAMPOLINE_FORCE;
                    p->vel.y    = force;
                    p->onGround = false;
                } else {
                    p->vel.y = 0.0f;
                }

                // Cancel a downward lunge on landing
                if (p->isLunging && p->lungeDir.y > 0.4f) p->isLunging = false;

            } else {
                // Hit the underside (ceiling)
                p->pos.y = pl->rect.y + pl->rect.height;
                p->vel.y = 0.0f;
            }
        } else {
            // ── Horizontal collision (wall) ───────────────────────────────────
            if (oLeft < oRight) {
                p->pos.x   = pl->rect.x - PLAYER_W;
                p->wallDir = 1;
            } else {
                p->pos.x   = pl->rect.x + pl->rect.width;
                p->wallDir = -1;
            }
            p->vel.x  = 0.0f;
            // World boundary walls are 4000 tall — don't treat them as jumpable walls
            if (pl->rect.height < 1000.0f) p->onWall = true;
        }

        pr = (Rectangle){ p->pos.x, p->pos.y, PLAYER_W, PLAYER_H };
    }

    // ── Collect coins ─────────────────────────────────────────────────────────
    for (int i = 0; i < level->coinCount; i++) {
        if (!level->coins[i].active) continue;
        Rectangle cr = { level->coins[i].pos.x - 8, level->coins[i].pos.y - 8, 16, 16 };
        if (CheckCollisionRecs(pr, cr)) {
            level->coins[i].active = false;
            p->coins++;
        }
    }

    // ── Collect hats ──────────────────────────────────────────────────────────
    for (int i = 0; i < level->hatCount; i++) {
        Hat *h = &level->hats[i];
        if (h->collected) continue;
        Rectangle hr = { h->pos.x - 14, h->pos.y - 22, 28, 26 };
        if (CheckCollisionRecs(pr, hr)) {
            h->collected = true;
            p->hatsOwned[h->type] = true;
        }
    }
}

// ── Level ────────────────────────────────────────────────────────────────────

// Helper: add a platform to the level
void AddPlatform(Level *l, float x, float y, float w, float h, PlatformType t) {
    if (l->platformCount >= MAX_PLATFORMS) return;
    int i = l->platformCount++;
    l->platforms[i].rect         = (Rectangle){ x, y, w, h };
    l->platforms[i].type         = t;
    l->platforms[i].active       = true;
    l->platforms[i].broken       = false;
    l->platforms[i].crumbleTimer = CRUMBLE_TIME;
    l->platforms[i].respawnTimer = 0.0f;
}

// Helper: add a coin to the level
void AddCoin(Level *l, float x, float y) {
    if (l->coinCount >= MAX_COINS) return;
    int i = l->coinCount++;
    l->coins[i].pos    = (Vector2){ x, y };
    l->coins[i].active = true;
}

// Helper: add a hat collectible to the level
void AddHat(Level *l, float x, float y, HatType t) {
    if (l->hatCount >= MAX_HATS) return;
    int i = l->hatCount++;
    l->hats[i].pos       = (Vector2){ x, y };
    l->hats[i].type      = t;
    l->hats[i].collected = false;
}

// Helper: add a patrol enemy (x,y = top-left of hitbox, left/right = patrol bounds)
void AddEnemy(Level *l, float x, float y, float left, float right) {
    if (l->enemyCount >= MAX_ENEMIES) return;
    int i = l->enemyCount++;
    l->enemies[i].pos        = (Vector2){ x, y };
    l->enemies[i].patrolLeft  = left;
    l->enemies[i].patrolRight = right;
    l->enemies[i].dir        = 1.0f;
    l->enemies[i].active     = true;
    l->enemies[i].dying      = false;
    l->enemies[i].dyingTimer = 0.0f;
}

// Build Stage 1 — coordinates from Tommy's percentage-based map description.
// All positions: x_world = x% * 40, y_world = y% * 40.
// World is 4000x4000, y increases downward.
//
// Layout:
//   Player starts on the long corridor (y=2720) next to the brown shop tent.
//   Go left/up through middle platforms to reach the enclosed room (top-left).
void InitLevel(Level *level) {
    level->platformCount = 0;
    level->coinCount     = 0;
    level->hatCount      = 0;
    level->enemyCount    = 0;
    level->keyActive     = true;
    level->keyPos        = (Vector2){ 3760, 3428 };   // above the "key platform" in the lava pit
    level->wonGame       = false;
    level->bgColor       = (Color){ 22, 26, 48, 255 };

    for (int i = 0; i < MAX_PLATFORMS; i++) level->platforms[i].active   = false;
    for (int i = 0; i < MAX_COINS;     i++) level->coins[i].active       = false;
    for (int i = 0; i < MAX_HATS;      i++) level->hats[i].collected     = false;
    for (int i = 0; i < MAX_ENEMIES;   i++) level->enemies[i].active     = false;

    // Shop sits on the spawn ceiling (y=3100) at x=1700
    level->shopRect = (Rectangle){ 1700, 2980, 140, 120 };

    // ── World boundaries ──────────────────────────────────────────────────────
    AddPlatform(level,     0,  -80, 4000,   80, PLAT_NORMAL);  // world ceiling
    AddPlatform(level,     0,    0,   80, 4000, PLAT_NORMAL);  // left wall
    AddPlatform(level,  3920,    0,   80, 4000, PLAT_NORMAL);  // right wall

    // ── Green ground (left 58%, bottom) ──────────────────────────────────────
    AddPlatform(level,    80, 3400, 2320,  200, PLAT_NORMAL);  // x=80–2400

    // ── Spawn ceiling (shop on top, player spawns here) ───────────────────────
    AddPlatform(level,  1700, 3100,  700,   80, PLAT_NORMAL);  // x=1700–2400

    // ── Lava pit (open top — player drops in off ground edge at x=2400) ───────
    // Walk off the green ground, fall in: ice → trampoline → key platform above
    AddPlatform(level,  2400, 3600, 1520,  200, PLAT_LAVA);    // lava floor
    AddPlatform(level,  2520, 3460,  280,   40, PLAT_ICE);     // ice
    AddPlatform(level,  3060, 3560,  160,   40, PLAT_TRAMPOLINE); // jump pad
    AddPlatform(level,  3500, 3460,  500,   40, PLAT_NORMAL);  // key platform

    // ── Right-side decorative alcoves ─────────────────────────────────────────
   
    AddPlatform(level,  2400, 3100, 1600,  80, PLAT_NORMAL);  // alcove 2 left wall
    

    // ── Main parkour P01–P17 (spawn → boss door, side-to-side) ───────────────
    // All vertical gaps ≤ 250 units, all horizontal gaps reachable at speed 240
    AddPlatform(level,  1700, 2880,  240,   40, PLAT_NORMAL);    // P01
    AddPlatform(level,  1300, 2720,  200,   40, PLAT_NORMAL);    // P02
    AddPlatform(level,   800, 2560,  200,   40, PLAT_CRUMBLING); // P03
    AddPlatform(level,   400, 2400,  200,   40, PLAT_ICE);       // P04
    AddPlatform(level,   700, 2240,  200,   40, PLAT_NORMAL);    // P05
    AddPlatform(level,  1100, 2080,  200,   20, PLAT_CRUMBLING); // P06
    AddPlatform(level,  1500, 1920,  200,   40, PLAT_NORMAL);    // P07
    AddPlatform(level,  2000, 1760,  180,   40, PLAT_ICE);       // P08
    AddPlatform(level,  2400, 1600,  180,   40, PLAT_NORMAL);    // P09
    AddPlatform(level,  2800, 1440,  180,   30, PLAT_CRUMBLING); // P10
    AddPlatform(level,  3200, 1280,  180,   40, PLAT_NORMAL);    // P11
    AddPlatform(level,  3500, 1120,  160,   40, PLAT_ICE);       // P12
    AddPlatform(level,  3200,  960,  160,   20, PLAT_CRUMBLING); // P13
    AddPlatform(level,  2900,  800,  160,   40, PLAT_NORMAL);    // P14
    AddPlatform(level,  2500,  640,  160,   40, PLAT_ICE);       // P15
    AddPlatform(level,  2200,  480,  160,   20, PLAT_NORMAL);    // P16
    AddPlatform(level,  1900,  320,  160,   40, PLAT_CRUMBLING); // P17

    // ── Sticky walls ─────────────────────────────────────────────────────────
    AddPlatform(level,   480, 2200,   60,  300, PLAT_STICKY);   // left
    AddPlatform(level,   2400, 2800,  60,  300, PLAT_STICKY);
    // ── Boss door (top centre) — land here with the key to win ───────────────
    AddPlatform(level,  1600,  160,  400,   80, PLAT_DOOR);

    // ── Coin room (top left) ──────────────────────────────────────────────────
    // Entry: right-wall gap y=720–820; approach via Branch A/B/C off P15
    AddPlatform(level,    80,  200, 1100,   80, PLAT_NORMAL);   // ceiling
    AddPlatform(level,  1180,  280,   80,  440, PLAT_NORMAL);   // right wall (gap y=720–820)
    AddPlatform(level,    80,  820, 1100,   80, PLAT_NORMAL);   // floor
    AddPlatform(level,   300,  600,  280,   30, PLAT_ICE);      // ice shelf inside
    AddPlatform(level,   800,  440,  240,   40, PLAT_NORMAL);   // normal platform inside
    AddPlatform(level,  2040,  740,  160,   40, PLAT_ICE);      // Branch A
    AddPlatform(level,  1600,  780,  160,   40, PLAT_NORMAL);   // Branch B
    AddPlatform(level,  1300,  820,  160,   40, PLAT_NORMAL);   // Branch C

    // ── Coins ─────────────────────────────────────────────────────────────────
    AddCoin(level,  1950, 3090);   // near spawn
    AddCoin(level,  2050, 3090);
    AddCoin(level,  2150, 3090);
    AddCoin(level,  1820, 2870);   // P01
    AddCoin(level,  1880, 2870);
    AddCoin(level,  1400, 2710);   // P02
    AddCoin(level,  1460, 2710);
    AddCoin(level,   860, 2550);   // P03
    AddCoin(level,   450, 2390);   // P04
    AddCoin(level,   750, 2230);   // P05
    AddCoin(level,  1150, 2070);   // P06
    AddCoin(level,  1550, 1910);   // P07
    AddCoin(level,  2050, 1750);   // P08
    AddCoin(level,  2450, 1590);   // P09
    AddCoin(level,  2850, 1430);   // P10
    AddCoin(level,  3250, 1270);   // P11
    AddCoin(level,  3550, 1110);   // P12
    AddCoin(level,  3250,  950);   // P13
    AddCoin(level,  2950,  790);   // P14
    AddCoin(level,  2550,  630);   // P15
    AddCoin(level,  2250,  470);   // P16
    AddCoin(level,  1950,  310);   // P17
    AddCoin(level,  3190, 3190);   // lava pit
    AddCoin(level,   350,  380);   // coin room x4
    AddCoin(level,   540,  380);
    AddCoin(level,   730,  430);
    AddCoin(level,   820,  430);

    // ── Spike strips (bottom-left ground — instant kill) ──────────────────────
    AddPlatform(level,   900, 3370,  200, 30, PLAT_SPIKE);
    AddPlatform(level,  1160, 3370,  200, 30, PLAT_SPIKE);

    // ── Crumbling early-path platforms (bottom-left stepping stones) ──────────
    
    AddPlatform(level,   360, 3160,  140, 30, PLAT_CRUMBLING);
    AddPlatform(level,   840, 3000,  140, 30, PLAT_CRUMBLING);

    // ── Sticky shortcut (far-left zigzag — hidden route up the left wall) ─────
    
    AddPlatform(level,   200, 1240,  300, 25, PLAT_STICKY);
    AddPlatform(level,   200, 1800,   40,  300, PLAT_STICKY);
    // ── Right-side trampolines (bounce path to black hat) ─────────────────────
    AddPlatform(level,  3600, 2200,   80, 25, PLAT_TRAMPOLINE);
    AddPlatform(level,  3700, 1700,   80, 25, PLAT_TRAMPOLINE);
    AddPlatform(level,  3720, 1320,   80, 25, PLAT_TRAMPOLINE);

    // ── Right sticky grab strip (between trampolines) ─────────────────────────
    AddPlatform(level,  3700, 1740,   60, 200, PLAT_STICKY);

    // ── Hats ──────────────────────────────────────────────────────────────────
    AddHat(level,  950, 415, HAT_COWBOY);   // brown cowboy hat — inside coin room
    AddHat(level, 3760,  680, HAT_TOP);     // black top hat — only reachable at peak of last trampoline bounce

    // ── Enemies ───────────────────────────────────────────────────────────────
    // pos.y = platform_top - ENEMY_H so they stand on the surface
    // P02 (x=1300, y=2720, w=200)
    AddEnemy(level, 1350, 2686, 1300, 1474);
    // P05 (x=700, y=2240, w=200)
    AddEnemy(level,  720, 2206,  700,  874);
    // P09 (x=2400, y=1600, w=180)
    AddEnemy(level, 2420, 1566, 2400, 2554);
    // P11 (x=3200, y=1280, w=180)
    AddEnemy(level, 3220, 1246, 3200, 3354);
    // Right decorative platform (x=2400, y=3100, w=1600) — two guards
    AddEnemy(level, 2550, 3066, 2450, 2780);
    AddEnemy(level, 3200, 3066, 3000, 3500);
    // Coin room floor (x=80, y=820, w=1100)
    AddEnemy(level,  400,  786,  150,  960);
}

// Handles crumbling platform timers, enemies, key pickup, and door win check
void UpdateLevel(Level *level, Player *p, float dt) {
    // ── Crumbling timers ──────────────────────────────────────────────────────
    for (int i = 0; i < level->platformCount; i++) {
        Platform *pl = &level->platforms[i];
        if (!pl->active || pl->type != PLAT_CRUMBLING) continue;

        if (pl->broken) {
            pl->respawnTimer -= dt;
            if (pl->respawnTimer <= 0.0f) {
                pl->broken       = false;
                pl->crumbleTimer = CRUMBLE_TIME;
            }
        } else if (p->standingPlatIdx == i) {
            pl->crumbleTimer -= dt;
            if (pl->crumbleTimer <= 0.0f) {
                pl->broken       = true;
                pl->respawnTimer = RESPAWN_TIME;
            }
        }
    }

    // ── Enemies ───────────────────────────────────────────────────────────────
    Rectangle pr = { p->pos.x, p->pos.y, PLAYER_W, PLAYER_H };
    for (int i = 0; i < level->enemyCount; i++) {
        Enemy *e = &level->enemies[i];
        if (!e->active) continue;

        if (e->dying) {
            e->dyingTimer -= dt;
            if (e->dyingTimer <= 0.0f) {
                e->active = false;
                AddCoin(level, e->pos.x + ENEMY_W / 2.0f, e->pos.y + ENEMY_H / 2.0f);
            }
            continue;
        }

        // Patrol movement
        e->pos.x += e->dir * ENEMY_SPEED * dt;
        if (e->pos.x <= e->patrolLeft)                { e->pos.x = e->patrolLeft;                e->dir = 1.0f; }
        if (e->pos.x + ENEMY_W >= e->patrolRight)     { e->pos.x = e->patrolRight - ENEMY_W;     e->dir = -1.0f; }

        // Killed by spear lunge
        if (p->isLunging) {
            Rectangle er = { e->pos.x, e->pos.y, ENEMY_W, ENEMY_H };
            if (CheckCollisionRecs(pr, er)) {
                e->dying      = true;
                e->dyingTimer = ENEMY_DIE_TIME;
            }
        }
    }

    // ── Key pickup ────────────────────────────────────────────────────────────
    if (level->keyActive) {
        Rectangle kr = { level->keyPos.x - 12, level->keyPos.y - 12, 24, 24 };
        if (CheckCollisionRecs(pr, kr)) {
            level->keyActive = false;
            p->hasKey        = true;
        }
    }

    // ── Door win check — player lands on PLAT_DOOR with the key ───────────────
    if (p->hasKey && p->standingPlatIdx >= 0) {
        if (level->platforms[p->standingPlatIdx].type == PLAT_DOOR)
            level->wonGame = true;
    }
}

// ── Drawing ──────────────────────────────────────────────────────────────────

void DrawLevel(Level *level, Player *p) {
    // Draw shop
    DrawRectangleRec(level->shopRect, BROWN);
    DrawRectangleLinesEx(level->shopRect, 2, DARKBROWN);
    DrawText("SHOP",
             (int)level->shopRect.x + 14,
             (int)level->shopRect.y + 24, 18, YELLOW);

    for (int i = 0; i < level->platformCount; i++) {
        Platform *pl = &level->platforms[i];
        if (!pl->active || pl->broken) continue;

        float x = pl->rect.x, y = pl->rect.y, w = pl->rect.width, h = pl->rect.height;

        switch (pl->type) {

            case PLAT_NORMAL: {
                // Stone body
                DrawRectangleRec(pl->rect, (Color){ 60, 80, 55, 255 });
                // Stone block grid lines (skip on very thin/tall walls)
                if (h >= 20 && h < 500) {
                    int blockW = 40;
                    for (float bx = x; bx < x + w; bx += blockW)
                        DrawLine((int)bx, (int)y + 4, (int)bx, (int)(y + h), (Color){ 40, 60, 35, 255 });
                    if (h >= 30)
                        DrawLine((int)x, (int)(y + h/2), (int)(x + w), (int)(y + h/2), (Color){ 40, 60, 35, 255 });
                }
                // Grass top strip
                if (h < 200)
                    DrawRectangle((int)x, (int)y, (int)w, 6, (Color){ 80, 200, 60, 255 });
                DrawRectangleLinesEx(pl->rect, 2, (Color){ 40, 120, 30, 255 });
                break;
            }

            case PLAT_ICE: {
                DrawRectangleRec(pl->rect, (Color){ 160, 220, 255, 255 });
                // Diagonal shimmer lines
                for (int s = 0; s < (int)(w / 18) + 1; s++) {
                    float sx = x + s * 18;
                    DrawLine((int)sx, (int)y, (int)(sx + 12), (int)(y + h),
                             (Color){ 255, 255, 255, 100 });
                }
                // Bright top edge
                DrawRectangle((int)x, (int)y, (int)w, 4, (Color){ 200, 240, 255, 255 });
                DrawRectangleLinesEx(pl->rect, 2, (Color){ 80, 160, 220, 255 });
                break;
            }

            case PLAT_CRUMBLING: {
                bool flash = (pl->crumbleTimer < 1.0f && (int)(pl->crumbleTimer * 6) % 2 == 0);
                Color fill = flash ? (Color){ 200, 50, 30, 255 } : (Color){ 110, 70, 40, 255 };
                DrawRectangleRec(pl->rect, fill);
                if (!flash) {
                    // Crack lines
                    DrawLine((int)(x + w*0.3f), (int)y,        (int)(x + w*0.2f), (int)(y+h),   (Color){ 70, 40, 20, 255 });
                    DrawLine((int)(x + w*0.6f), (int)y,        (int)(x + w*0.7f), (int)(y+h/2), (Color){ 70, 40, 20, 255 });
                    DrawLine((int)(x + w*0.7f), (int)(y+h/2),  (int)(x + w*0.55f),(int)(y+h),   (Color){ 70, 40, 20, 255 });
                }
                DrawRectangleLinesEx(pl->rect, 2, (Color){ 160, 100, 50, 255 });
                break;
            }

            case PLAT_TRAMPOLINE: {
                DrawRectangleRec(pl->rect, (Color){ 180, 30, 30, 255 });
                // Spring coils at top
                int coils = (int)(w / 16);
                for (int c = 0; c < coils; c++) {
                    float cx2 = x + c * 16 + 4;
                    DrawLine((int)cx2,      (int)y,        (int)(cx2 + 8), (int)(y + 8),  WHITE);
                    DrawLine((int)(cx2+8),  (int)(y + 8),  (int)cx2,       (int)(y + 16), WHITE);
                }
                DrawRectangleLinesEx(pl->rect, 2, (Color){ 220, 50, 50, 255 });
                break;
            }

            case PLAT_STICKY: {
                DrawRectangleRec(pl->rect, (Color){ 50, 110, 20, 255 });
                DrawRectangleLinesEx(pl->rect, 2, (Color){ 40, 160, 20, 255 });
                break;
            }

            case PLAT_LAVA: {
                DrawRectangleRec(pl->rect, (Color){ 180, 60, 10, 255 });
                // Animated bubble row near top
                float t = (float)GetTime();
                int bubbles = (int)(w / 30);
                for (int b = 0; b < bubbles; b++) {
                    float bx = x + b * 30 + 15 + sinf(t * 2.0f + b) * 6.0f;
                    float by = y + 10 + cosf(t * 1.5f + b * 0.7f) * 5.0f;
                    DrawCircle((int)bx, (int)by, 6, (Color){ 255, 160, 30, 220 });
                    DrawCircleLines((int)bx, (int)by, 6, (Color){ 255, 80, 0, 180 });
                }
                // Hot glow strip at top
                DrawRectangle((int)x, (int)y, (int)w, 8, (Color){ 255, 120, 0, 200 });
                DrawRectangleLinesEx(pl->rect, 2, (Color){ 255, 50, 0, 255 });
                break;
            }

            case PLAT_SPIKE: {
                DrawRectangleRec(pl->rect, (Color){ 60, 60, 60, 255 });
                DrawRectangleLinesEx(pl->rect, 2, GRAY);
                int count = (int)(w / 14);
                for (int s = 0; s < count; s++) {
                    float sx = x + s * 14 + 7;
                    DrawTriangle(
                        (Vector2){ sx,     y - 12 },
                        (Vector2){ sx - 6, y },
                        (Vector2){ sx + 6, y },
                        (Color){ 180, 180, 180, 255 }
                    );
                    DrawTriangleLines(
                        (Vector2){ sx,     y - 12 },
                        (Vector2){ sx - 6, y },
                        (Vector2){ sx + 6, y },
                        DARKGRAY
                    );
                }
                break;
            }

            case PLAT_DOOR: {
                // Gate/door visual — gold frame with portcullis bars
                bool hasKey = p->hasKey;
                Color gateColor = hasKey ? (Color){ 200, 170, 20, 255 } : (Color){ 80, 80, 90, 255 };
                Color barColor  = hasKey ? (Color){ 255, 220, 60, 255 } : (Color){ 100, 100, 110, 255 };
                DrawRectangleRec(pl->rect, (Color){ 20, 18, 30, 255 });
                // Vertical bars
                int bars = (int)(w / 30);
                for (int b = 0; b < bars; b++) {
                    float bx = x + b * (w / bars) + (w / bars) / 2.0f;
                    DrawRectangle((int)bx - 3, (int)y, 6, (int)h, barColor);
                }
                // Horizontal rails
                DrawRectangle((int)x, (int)y,      (int)w, 8, gateColor);
                DrawRectangle((int)x, (int)(y+h-8),(int)w, 8, gateColor);
                DrawRectangleLinesEx(pl->rect, 3, gateColor);
                // Keyhole icon centre
                if (!hasKey) {
                    int kx = (int)(x + w/2), ky = (int)(y + h/2);
                    DrawCircle(kx, ky - 4, 7, (Color){ 50, 50, 60, 255 });
                    DrawCircleLines(kx, ky - 4, 7, gateColor);
                    DrawRectangle(kx - 3, ky - 4, 6, 12, (Color){ 50, 50, 60, 255 });
                    DrawRectangleLinesEx((Rectangle){ kx-3, ky-4, 6, 12 }, 1, gateColor);
                } else {
                    // Glowing "OPEN" when player has key
                    DrawText("ENTER", (int)(x + w/2) - MeasureText("ENTER", 18)/2, (int)(y + h/2) - 9, 18,
                             (Color){ 255, 230, 80, 255 });
                }
                break;
            }

            default:
                DrawRectangleRec(pl->rect, DARKGREEN);
                DrawRectangleLinesEx(pl->rect, 2, GREEN);
        }
    }

    // Draw key in the lava section
    if (level->keyActive) {
        float kx = level->keyPos.x;
        float ky = level->keyPos.y;
        float bob = sinf((float)GetTime() * 3.0f) * 4.0f;
        ky += bob;
        // Key shape: circle head + shaft + teeth
        DrawCircle((int)kx, (int)ky,      8, GOLD);
        DrawCircle((int)kx, (int)ky,      5, DARKBROWN);
        DrawCircleLines((int)kx, (int)ky, 8, YELLOW);
        DrawRectangle((int)kx + 6, (int)ky - 2, 18, 4, GOLD);     // shaft
        DrawRectangle((int)kx + 18,(int)ky + 2,  4, 6, GOLD);     // tooth 1
        DrawRectangle((int)kx + 12,(int)ky + 2,  4, 4, GOLD);     // tooth 2
        // Glow
        DrawCircleLines((int)kx, (int)ky, 14, Fade(YELLOW, 0.35f + sinf((float)GetTime()*4)*0.15f));
    }

    // Draw coins
    for (int i = 0; i < level->coinCount; i++) {
        if (!level->coins[i].active) continue;
        int cx = (int)level->coins[i].pos.x;
        int cy = (int)level->coins[i].pos.y;
        DrawCircle(cx, cy, 8, GOLD);
        DrawCircleLines(cx, cy, 8, YELLOW);
    }

    // Draw hat collectibles
    for (int i = 0; i < level->hatCount; i++) {
        Hat *h = &level->hats[i];
        if (h->collected) continue;
        int hx = (int)h->pos.x;
        int hy = (int)h->pos.y;
        if (h->type == HAT_TOP) {
            DrawRectangle(hx - 8,  hy - 22, 16, 20, BLACK);      // crown
            DrawRectangle(hx - 14, hy -  3, 28,  4, BLACK);      // brim
            DrawRectangleLinesEx((Rectangle){ hx-14, hy-3, 28, 4 }, 1, DARKGRAY);
        } else if (h->type == HAT_COWBOY) {
            DrawRectangle(hx - 8,  hy - 14, 16, 12, BROWN);      // crown
            DrawRectangle(hx - 18, hy -  3, 36,  4, DARKBROWN);  // brim
            DrawRectangleLinesEx((Rectangle){ hx-18, hy-3, 36, 4 }, 1, ORANGE);
        }
        // Subtle glow so it's visible
        DrawCircleLines(hx, hy - 10, 18, Fade(YELLOW, 0.35f));
    }

    // Draw enemies
    DrawEnemies(level);
}

void DrawEnemies(Level *level) {
    for (int i = 0; i < level->enemyCount; i++) {
        Enemy *e = &level->enemies[i];
        if (!e->active) continue;

        int ex = (int)e->pos.x;
        int ey = (int)e->pos.y;

        // Flash white/red when dying
        if (e->dying) {
            bool flash = (int)(e->dyingTimer * 12) % 2 == 0;
            Color dc = flash ? WHITE : RED;
            DrawRectangle(ex, ey, ENEMY_W, ENEMY_H, dc);
            continue;
        }

        bool facingRight = (e->dir > 0);

        // Body
        DrawRectangle(ex, ey + 6, ENEMY_W, ENEMY_H - 6, (Color){ 60, 140, 60, 255 });
        // Head
        DrawRectangle(ex + 4, ey, ENEMY_W - 8, 14, (Color){ 100, 170, 80, 255 });
        // Eyes
        int eyeX = facingRight ? ex + ENEMY_W - 8 : ex + 4;
        DrawRectangle(eyeX, ey + 3, 4, 4, RED);
        // Outline
        DrawRectangleLinesEx((Rectangle){ ex, ey, ENEMY_W, ENEMY_H }, 1, DARKGREEN);
    }
}

void DrawPlayer(Player *p, Camera2D cam) {
    // Flash while invincible
    if (p->invincibleTimer > 0.0f && (int)(p->invincibleTimer * 8) % 2 == 0) return;

    // ── Draw knight sprite ────────────────────────────────────────────────────
    // The frame is 120x80 but the character sits in the lower-centre portion.
    // Draw the whole frame at 2× scale, centred on the hitbox horizontally,
    // and aligned so the character feet sit at the hitbox bottom.
    float drawW = KNIGHT_FRAME_W * 2.0f;   // 240
    float drawH = KNIGHT_FRAME_H * 2.0f;   // 160
    float drawX = p->pos.x + PLAYER_W / 2.0f - drawW / 2.0f;  // centre on hitbox
    float drawY = p->pos.y + PLAYER_H - drawH;                  // feet aligned

    if (gKnightTex.id != 0) {
        // Flip source width to mirror the sprite when facing left
        float srcW = p->facingRight ? (float)KNIGHT_FRAME_W : -(float)KNIGHT_FRAME_W;
        Rectangle src = { 0.0f, 0.0f, srcW, (float)KNIGHT_FRAME_H };
        Rectangle dst = { drawX, drawY, drawW, drawH };
        Color tint = p->isLunging ? ORANGE : WHITE;
        DrawTexturePro(gKnightTex, src, dst, (Vector2){0, 0}, 0.0f, tint);
    } else {
        DrawRectangle((int)p->pos.x, (int)p->pos.y, PLAYER_W, PLAYER_H,
                      p->isLunging ? ORANGE : BLUE);
    }

    // ── Spear — only during lunge, rotated to match lunge direction ──────────
    if (p->isLunging) {
        // Hand sits at ~60% down the sprite, offset left/right from centre
        float cx = p->pos.x + PLAYER_W / 2.0f + (p->facingRight ? 6.0f : -6.0f);
        float cy = drawY + drawH * 0.60f;

        // The spear PNG has its tip at top-left and handle at bottom-right (~45 deg).
        // Natural tip angle = -135 deg, so we add 135 to align with lungeDir.
        float angle = atan2f(p->lungeDir.y, p->lungeDir.x) * RAD2DEG + 135.0f;

        // Draw size — 90x90 keeps it proportionate to the knight
        float sz = 90.0f;
        // Origin at the handle end (~87% along the diagonal = bottom-right area)
        Vector2 origin = { sz * 0.87f, sz * 0.87f };

        Rectangle src = { 0, 0, 360, 360 };
        Rectangle dst = { cx, cy, sz, sz };
        DrawTexturePro(gSpearTex, src, dst, origin, angle, WHITE);
    }

    // ── Wall slide spark ──────────────────────────────────────────────────────
    if (p->onWall && !p->onGround) {
        int wx = (p->wallDir > 0) ? (int)p->pos.x + PLAYER_W : (int)p->pos.x;
        DrawCircle(wx, (int)p->pos.y + PLAYER_H - 6, 5, ORANGE);
    }

    // ── Equipped hat — sits on top of the knight's head ───────────────────────
    if (p->equippedHat != HAT_NONE) {
        int hx = (int)p->pos.x + PLAYER_W / 2 + (p->facingRight ? -5 : 5);
        int hy = (int)p->pos.y - 35; // tweak this value to move hat up/down
        if (p->equippedHat == HAT_TOP) {
            DrawRectangle(hx - 8,  hy - 20, 16, 18, BLACK);
            DrawRectangle(hx - 13, hy -  3, 26,  4, BLACK);
        } else if (p->equippedHat == HAT_COWBOY) {
            DrawRectangle(hx - 8,  hy - 13, 16, 11, BROWN);
            DrawRectangle(hx - 17, hy -  3, 34,  4, DARKBROWN);
        }
    }
}

void DrawHUD(Player *p) {
    // HP as coloured squares (top left)
    for (int i = 0; i < p->maxHp; i++) {
        Color hc = (i < p->hp) ? RED : DARKGRAY;
        DrawRectangle(20 + i * 30, 18, 22, 22, hc);
    }

    // Coin count
    DrawCircle(22, 60, 9, GOLD);
    DrawText(TextFormat("%d", p->coins), 38, 53, 22, GOLD);

    // Lunge indicator — top right
    const char *msg = (p->lungesLeft > 0) ? "LUNGE READY  [Click]"
                                          : "Land to recharge lunge";
    Color mc = (p->lungesLeft > 0) ? SKYBLUE : GRAY;
    DrawText(msg, SCREEN_WIDTH - MeasureText(msg, 20) - 16, 18, 20, mc);

    // Wall slide hint
    if (p->onWall && !p->onGround)
        DrawText("WALL SLIDE — Space to jump",
                 SCREEN_WIDTH/2 - MeasureText("WALL SLIDE — Space to jump", 20)/2,
                 SCREEN_HEIGHT - 52, 20, ORANGE);
}

void DrawMenu(void) {
    ClearBackground((Color){ 18, 18, 40, 255 });

    const char *t = "SPEAR KNIGHT";
    DrawText(t, SCREEN_WIDTH/2 - MeasureText(t, 80)/2, 110, 80, YELLOW);

    const char *s = "Climb to the top. Fight the boss.";
    DrawText(s, SCREEN_WIDTH/2 - MeasureText(s, 26)/2, 215, 26, LIGHTGRAY);

    const char *e = "ENTER — Start";
    DrawText(e, SCREEN_WIDTH/2 - MeasureText(e, 32)/2, 330, 32, WHITE);

    int lx = SCREEN_WIDTH/2 - 190;
    DrawText("Controls:",                                    lx, 420, 22, GRAY);
    DrawText("A / D  or  Arrow Keys  — Move",               lx, 452, 20, LIGHTGRAY);
    DrawText("Space                  — Jump / Wall Jump",    lx, 478, 20, LIGHTGRAY);
    DrawText("Left Click             — Spear Lunge to mouse",lx, 504, 20, LIGHTGRAY);
    DrawText("Lunge recharges when you touch ground or wall",lx, 530, 18, GRAY);
}

void DrawShop(Player *p, bool *open) {
    // Dark overlay behind the panel
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.72f));

    int pw = 500, ph = 560;
    int px = SCREEN_WIDTH/2  - pw/2;
    int py = SCREEN_HEIGHT/2 - ph/2;

    DrawRectangle(px, py, pw, ph, (Color){ 38, 32, 22, 255 });
    DrawRectangleLinesEx((Rectangle){ px, py, pw, ph }, 3, BROWN);

    const char *title = "TRAVELLER'S SHOP";
    DrawText(title, px + pw/2 - MeasureText(title, 28)/2, py + 18, 28, YELLOW);
    DrawText(TextFormat("Coins: %d", p->coins), px + 20, py + 60, 20, GOLD);

    // Shop items — name, cost, and which upgrade to apply (index 0-3)
    const char *names[] = {
        "Speed Up         (10 coins)",
        "Double Lunge     (20 coins)",
        "Extra Health     (15 coins)"
    };
    int costs[] = { 10, 20, 15 };

    for (int i = 0; i < 3; i++) {
        int iy = py + 106 + i * 66;
        Rectangle btn = { px + 28, iy, pw - 56, 52 };
        bool hover = CheckCollisionPointRec(GetMousePosition(), btn);

        DrawRectangleRec(btn, hover ? (Color){ 78, 58, 28, 255 } : (Color){ 52, 42, 24, 255 });
        DrawRectangleLinesEx(btn, 2, BROWN);
        DrawText(names[i], (int)btn.x + 14, (int)btn.y + 16, 20, hover ? YELLOW : WHITE);

        if (hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && p->coins >= costs[i]) {
            p->coins -= costs[i];
            if (i == 0) { p->speedMult  += 0.25f; if (p->speedMult > 2.0f) p->speedMult = 2.0f; }
            if (i == 1)   p->maxLunges  = 2;
            if (i == 2) { p->maxHp++;  p->hp++; }
        }
    }

    // ── Hat equip section ─────────────────────────────────────────────────────
    int hsY = py + 106 + 3 * 66 + 14;
    DrawLine(px + 20, hsY - 8, px + pw - 20, hsY - 8, (Color){ 80, 60, 30, 255 });
    DrawText("Hats:", px + 20, hsY, 20, LIGHTGRAY);

    const char *hatNames[] = { "", "Top Hat", "Cowboy Hat" };
    bool anyHat = false;
    int hatBtnY = hsY + 28;
    for (int h = 1; h < HAT_COUNT; h++) {
        if (!p->hatsOwned[h]) continue;
        anyHat = true;
        Rectangle hbtn = { px + 28, hatBtnY, pw - 56, 40 };
        bool hov = CheckCollisionPointRec(GetMousePosition(), hbtn);
        bool eq  = (p->equippedHat == (HatType)h);
        Color bc = eq  ? (Color){ 80, 60, 20, 255 } :
                   hov ? (Color){ 78, 58, 28, 255 } :
                         (Color){ 52, 42, 24, 255 };
        DrawRectangleRec(hbtn, bc);
        DrawRectangleLinesEx(hbtn, 2, eq ? YELLOW : BROWN);
        DrawText(TextFormat("%s%s", hatNames[h], eq ? "  [equipped]" : ""),
                 (int)hbtn.x + 14, (int)hbtn.y + 10, 18, eq ? YELLOW : WHITE);
        if (hov && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
            p->equippedHat = (p->equippedHat == (HatType)h) ? HAT_NONE : (HatType)h;
        hatBtnY += 50;
    }
    if (!anyHat)
        DrawText("No hats found yet", px + 28, hsY + 28, 18, DARKGRAY);

    DrawText("C — Close", px + pw/2 - MeasureText("C — Close", 20)/2, py + ph - 34, 20, GRAY);
    if (IsKeyPressed(KEY_C)) *open = false;
}

void DrawGameOver(int coins, int best) {
    ClearBackground((Color){ 40, 10, 10, 255 });

    const char *t = "GAME OVER";
    DrawText(t, SCREEN_WIDTH/2 - MeasureText(t, 80)/2, 175, 80, RED);

    char buf[64];
    sprintf(buf, "Coins: %d", coins);
    DrawText(buf, SCREEN_WIDTH/2 - MeasureText(buf, 38)/2, 308, 38, GOLD);

    char hbuf[64];
    sprintf(hbuf, "Best: %d", best);
    DrawText(hbuf, SCREEN_WIDTH/2 - MeasureText(hbuf, 28)/2, 362, 28, YELLOW);

    const char *r = "ENTER — Menu     R — Restart";
    DrawText(r, SCREEN_WIDTH/2 - MeasureText(r, 24)/2, 474, 24, LIGHTGRAY);
}

void DrawWin(void) {
    ClearBackground((Color){ 10, 30, 10, 255 });

    const char *t = "YOU WIN!";
    DrawText(t, SCREEN_WIDTH/2 - MeasureText(t, 90)/2, 150, 90, GOLD);

    const char *s = "You found the key and opened the gate.";
    DrawText(s, SCREEN_WIDTH/2 - MeasureText(s, 26)/2, 270, 26, LIGHTGRAY);

    const char *s2 = "The kingdom is saved.";
    DrawText(s2, SCREEN_WIDTH/2 - MeasureText(s2, 24)/2, 308, 24, GREEN);

    const char *e = "ENTER — Menu";
    DrawText(e, SCREEN_WIDTH/2 - MeasureText(e, 28)/2, 430, 28, WHITE);
}
