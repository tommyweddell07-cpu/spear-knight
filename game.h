// game.h — Spear Knight structs, enums and constants
// Tommy Skirving — Heriot-Watt University B37VB Praxis

#ifndef GAME_H
#define GAME_H

#include "raylib.h"
#include <stdbool.h>

// ── Screen ──────────────────────────────────────────────────────────────────
#define SCREEN_WIDTH   1280
#define SCREEN_HEIGHT  720
#define TITLE          "Spear Knight"
#define TARGET_FPS     60

// ── World ───────────────────────────────────────────────────────────────────
#define WORLD_WIDTH    4000
#define WORLD_HEIGHT   4000

// ── Physics ─────────────────────────────────────────────────────────────────
#define GRAVITY           900.0f
#define JUMP_FORCE       -500.0f
#define PLAYER_SPEED      180.0f
#define WALL_SLIDE_SPEED  100.0f   // max downward speed while wall sliding
#define ICE_DECEL         0.994f   // velocity multiplier per frame on ice (very slippery)
#define ICE_ACCEL         3.0f    // how quickly you build speed on ice (multiplier of spd)
#define TRAMPOLINE_FORCE -820.0f   // upward force on trampoline bounce

// ── Lunge ───────────────────────────────────────────────────────────────────
#define LUNGE_FORCE    950.0f
#define LUNGE_DURATION 0.19f       // seconds the lunge velocity is applied

// ── Player ──────────────────────────────────────────────────────────────────
#define PLAYER_W       28
#define PLAYER_H       38
#define PLAYER_MAX_HP  5
#define INVINCIBLE_DUR 1.2f        // invincibility frames after taking damage

// ── Crumbling platforms ─────────────────────────────────────────────────────
#define CRUMBLE_TIME   1.5f        // seconds before platform breaks when stood on
#define RESPAWN_TIME   10.0f       // seconds before broken platform comes back

// ── Camera ──────────────────────────────────────────────────────────────────
#define CAM_LERP       6.0f        // how fast the camera follows the player

// ── Limits ──────────────────────────────────────────────────────────────────
#define MAX_PLATFORMS  80
#define MAX_COINS      40
#define MAX_HATS       8
#define MAX_ENEMIES    20

// ── Enemies ─────────────────────────────────────────────────────────────────
#define ENEMY_W        26
#define ENEMY_H        34
#define ENEMY_SPEED    75.0f
#define ENEMY_DIE_TIME 0.45f

// ── Enums ───────────────────────────────────────────────────────────────────

typedef enum {
    STATE_MENU,
    STATE_PLAYING,
    STATE_SHOP,
    STATE_GAME_OVER,
    STATE_WIN
} GameState;

typedef enum {
    HAT_NONE = 0,
    HAT_TOP,      // black top hat  (right side, trampolines to reach)
    HAT_COWBOY,   // brown cowboy hat (top left, coin room)
    HAT_COUNT
} HatType;

typedef enum {
    PLAT_NORMAL,
    PLAT_ICE,        // player slides — low friction
    PLAT_CRUMBLING,  // breaks 3s after stepped on, respawns after 10s
    PLAT_TRAMPOLINE, // bounces player upward
    PLAT_STICKY,     // player slides slowly and can jump off
    PLAT_LAVA,       // bounces player and deals damage
    PLAT_SPIKE,      // instant damage on contact
    PLAT_DOOR        // locked gate — land here with key to win
} PlatformType;

// ── Structs ─────────────────────────────────────────────────────────────────

typedef struct {
    Vector2 pos;
    float   patrolLeft;
    float   patrolRight;
    float   dir;        // +1.0 = right, -1.0 = left
    bool    active;
    bool    dying;
    float   dyingTimer;
} Enemy;

typedef struct {
    Vector2 pos;
    Vector2 vel;
    bool    onGround;
    bool    onWall;
    int     wallDir;          // -1 = left wall, +1 = right wall
    int     standingPlatIdx;  // index of platform being stood on (-1 if none)
    bool    isLunging;
    float   lungeTimer;
    Vector2 lungeDir;         // normalised direction of lunge
    bool    facingRight;
    int     hp;
    int     maxHp;
    int     coins;
    float   invincibleTimer;
    // Upgrades from shop
    float   speedMult;        // speed multiplier (default 1.0)
    float   damageMult;
    int     maxLunges;        // 1 normally, 2 after double-lunge upgrade
    int     lungesLeft;       // lunges available before touching ground/wall
    HatType equippedHat;
    bool    hatsOwned[HAT_COUNT];
    bool    hasKey;
} Player;

typedef struct {
    Rectangle    rect;
    PlatformType type;
    bool         active;
    bool         broken;          // true while crumbled and waiting to respawn
    float        crumbleTimer;    // counts down to 0 when player stands on it
    float        respawnTimer;    // counts down to 0 when broken
} Platform;

typedef struct {
    Vector2 pos;
    bool    active;
} Coin;

typedef struct {
    Vector2 pos;
    HatType type;
    bool    collected;
} Hat;

typedef struct {
    Platform  platforms[MAX_PLATFORMS];
    Coin      coins[MAX_COINS];
    int       platformCount;
    int       coinCount;
    Hat       hats[MAX_HATS];
    int       hatCount;
    Enemy     enemies[MAX_ENEMIES];
    int       enemyCount;
    Vector2   keyPos;
    bool      keyActive;
    Color     bgColor;
    Rectangle shopRect;
    bool      wonGame;
} Level;

#endif // GAME_H
