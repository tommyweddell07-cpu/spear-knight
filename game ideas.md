# Spear Knight — Game Design Document

Inspired by Jump King.

---

## Concept

Climb to the top of the map and fight the final boss. The camera follows the player smoothly upward as they discover the map — it should feel like exploration.

---

## Controls & Physics

- **Arrow keys** — move left/right
- **Space** — jump
- **Left click** — spear lunge toward the mouse cursor
- Player slides down walls at roughly half the speed of a normal fall
- Player sticks to slimy walls (can jump off normally)
- Player slides on ice platforms if moving across them (momentum carries, friction is low)
- Normal friction on regular platforms — player slows to a stop
- Trampolines bounce the player depending on angle
- Spikes kill the player instantly

---

## Spear Lunge

- Player lunges in the direction of the mouse cursor on left click
- Lunge cooldown only begins once the player touches the ground or a wall (not mid-air)
- Spear damages enemies based on their hit points
- Spear can bounce off trampolines for extra height
- Player can still jump normally off sticky blocks

---

## Item Shop

- Physical shop in the world — a small brown tent near the player spawn
- Player clicks on it to open
- Upgrades available (purchased with coins dropped by enemies):
  - Increased speed
  - Increased damage
  - Double lunge — lunge twice before cooldown kicks in
  - Cooldown reduction
  - Regenerating shield
  - Extra base health

---

## Enemies

### Simple Enemies
- Ground patrol: moves back and forth in a fixed pattern
- Flying patrol: moves back and forth in the air (acts more like a moving obstacle)
- All simple enemies drop a coin on death
- Mob spawners (simple enemies spawn from a fixed point)

### Complex Enemies
- Homing flyer: locks onto the player when on screen and flies toward them
- Fire thrower: launches slow fireballs at the player, low HP

---

## Map Layout — Stage 1

Map reference: `Untitled-2026-03-26-1730.png`

### Platform Types (by colour in the drawing)
| Colour | Type |
|--------|------|
| Green | Normal grass platforms |
| Blue | Ice — low friction, player slides |
| Black | Crumbling — breaks 3 seconds after stepped on, respawns after 10 |
| Orange | Lava — bounces player upward but deals damage |
| Red dots with black bit | Trampolines |

### Layout (bottom to top)

**Start area (bottom)**
- Player spawns on the medium platform next to the shop
- Shop (brown tent) is right next to spawn — first thing you see
- Large ground platform runs across the bottom
- Lava section is to the bottom right — this is where the first key is
- A simple enemy patrols near the lava

**Left side — tutorial wall**
- Tall vertical wall on the left edge
- Player learns wall sliding and lunge here
- Leads upward via parkour into the enclosed room at the top

**Enclosed room (upper left)**
- Walled-off box at the top of the left wall section
- First flying enemy (homing) is inside — this is where you fight it
- Acts as a normal walled room, player has to climb the left parkour to reach it

**Middle section**
- Open platforming area, mix of green and black (crumbling) platforms
- Gets harder as you go higher
- Hidden coins scattered around (behind objects or inside transparent blocks)

**Right side**
- Mix of green, blue (ice) and black platforms
- Tall green rectangles = right wall of the map
- Gets progressively harder going upward
- Black platforms require timing (crumble + respawn)
- Ice platforms require momentum control

**Top right**
- Brown platform — boss door / stage exit
- Reached after collecting the key from the lava section and unlocking the door

---

## Boss

- 3 phases (not fully designed yet)
- Located past the boss door at the top of the map

---

## Camera

- Follows the player smoothly at all times
- Feels like the player is discovering the map as they climb
- Similar feel to Geometry Dash platformer mode
