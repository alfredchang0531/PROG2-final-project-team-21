# Bow & Sword

Team 21's final project for Introduction to Programming II (CSI2P). It is a top-down survival action game, written in C++17 with Allegro 5 on top of the course's tower-defense template.

Monsters come at you from every side. You fight them with a bow and a sword, collect EXP to level up and choose upgrades. Survive until 5:00, when the Skeleton King appears, and defeat it to win.

*"Bow & Sword" is a placeholder title.*

## How to play

| Key | Action |
|---|---|
| W A S D | Move |
| Mouse | Aim |
| F | Switch between bow and sword |
| Left click | Bow: shoot (hold to keep shooting). Sword: slash |
| Right click | Bow: aim (slower walk, faster and straighter arrows). Sword: block attacks from the front |
| Space | Fire the ultimate once it is charged |
| 1 / 2 / 3 | Choose an upgrade on level up (or click it) |
| Esc | Pause: R restart, Q main menu |

- **Lose:** you have 5 hearts, and a hit costs one. After a hit you are safe for 1 s.
- **Items:** monsters drop EXP gems, sometimes a heart, and sometimes a potion:
  - Haste doubles attack speed for 10 s.
  - Invincible blocks all damage for 5 s.
  - Fury doubles attack for 10 s.
- **Ultimate:** every kill adds a charge, and 30 charges let you use it. The bow's ultimate is Arrow Rain; the sword's is Whirlwind.

Cheats for the demo:

| Key | Cheat |
|---|---|
| F1 | Invincible on / off |
| F2 | Jump the clock to 4:50 (the boss comes at 5:00) |
| F3 | Debug view (hit boxes and difficulty numbers) |

In the debug view:
- 1–5 spawn a goblin, mushroom, skeleton, flying eye or healer at the mouse.
- L levels up.
- U fills the ultimate.

## Building and running (Windows)

Some files from the course template are not in this repository (see `.gitignore`), so copy them in first:
- the `MinGW/` and `allegro/` folders, next to `SourceCode/`;
- the DLLs (`allegro_monolith-5.2.dll`, `allegro_monolith-debug-5.2.dll`, `libgcc_s_seh-1.dll`, `libstdc++-6.dll`, `libwinpthread-1.dll`), into `SourceCode/`.

Then build from `SourceCode` in PowerShell:

```powershell
cd SourceCode
$env:Path = "$PWD\..\MinGW\bin;" + $env:Path
cmd /c "make debug"
.\game.exe
```

- `make release` makes an optimized build.
- Run the game from `SourceCode`, because asset paths start with `./assets`.
- Every `.cpp` file needs a unique name, even in different folders: the makefile puts all object files in one folder.

The template's makefile also has Mac and Linux targets (see `SourceCode/macOS_allegro_install.sh`), but we have only built on Windows.

## Code structure

| Folder | Contents |
|---|---|
| `core/` | `Entity` (position, hit box, facing), `Animation`, `Camera`, `WorldMap`, `GameMath` |
| `hero/` | `Hero`, `Experience`, `Buff`; weapons `Bow` and `Sword`; ultimates `ArrowRain` and `Whirlwind` |
| `enemies/` | `Enemy` and its six kinds; `Spawner` (when and where enemies appear) |
| `projectiles/` | `Projectile` and its six kinds |
| `pickups/` | `Pickup`: EXP gems, hearts, potions |
| `effects/` | Short visual effects: sparks, heal glow, summoning circle, floating text, falling arrows |
| `upgrades/` | `Upgrade` (11 upgrades) and `UpgradePool` (draws 3 choices) |
| `ui/` | `HUD`, `MainMenu`, `HowToScreen`, `LevelUpScreen`, `PauseScreen`, `ResultScreen` |
| `data/` | The template's singletons: `DataCenter` (game state), `OperationCenter` (collisions and draw order), `ImageCenter`, `FontCenter`, `SoundCenter`, `GIFCenter` |
| `shapes/`, `algif5/` | From the template: hit-box shapes and GIF loading |
| `tools/make_sounds.py` | Makes our sound effects (Python) |

Class hierarchy:

```
Object
├── Entity
│   ├── Hero
│   └── Enemy ── Goblin, Skeleton, Mushroom, FlyingEye, Healer, SkeletonKing
├── Projectile ── Arrow, SwordWave, Spore, Laser, DarkOrb, Meteor
└── Pickup ── ExpGem, HeartPickup, Potion

Weapon ── Bow, Sword
Ultimate ── ArrowRain, Whirlwind
Effect ── SpriteEffect, Spark, HealEffect, SummonPortal, FloatingText, FallingArrow
Upgrade ── 11 upgrades (Swift Feet, Strength, Multishot, Mirror Guard, ...)
Shape ── Point, Circle, Rectangle          (from the template)
```

The game code calls only the base classes, and each subclass fills in its own behaviour. Some examples:

- `Weapon::create_ultimate()`: the bow returns an `ArrowRain`, the sword a `Whirlwind`.
- `Enemy`: each kind fills in its own movement, attack and skill hooks.
- `Projectile`: each kind decides its own hit test and what happens after a hit. A laser is a fixed beam; a spore pops where it lands.
- `Upgrade::apply()`: each upgrade changes the hero in its own way.

## Development log

### Phase 0: template cleanup (`b673eab`, 2026-12-13)
- Removed the tower-defense code (towers, monsters, levels, shop, player) and its assets.
- Fixed bugs in the template:
  - `Hero.cpp` did not compile.
  - The point-in-circle overlap test was inverted.
  - The mouse side buttons wrote past `mouse_state`.
  - The start sound kept a pointer that `SoundCenter` could free.
- The window is 1280×720 and Esc pauses. Keys are released when the window loses focus.

### Phase 1: hero and camera (`b673eab`, 2026-12-13)
- `Animation` plays sprite-sheet strips. It works out the frame count from the image width.
- `Camera` follows the hero smoothly and never shows anything outside the world.
- `WorldMap` is a 3840×2160 grass field with a border.
- The `Entity` base class has the position, a circle hit box and the facing direction.
- The hero:
  - moves with WASD, and moves no faster diagonally;
  - faces the mouse;
  - has idle and walk animations in 4 directions.
- F3 turns on a debug view.

### Phase 2: combat (`5ded38c`, `e9f30bf`, 2026-12-13 to 12-18)
- The `Weapon` base class has two kinds, `Bow` and `Sword`.
  - Bow: left click shoots and right click aims.
  - Sword: left click slashes in a fan that knocks enemies back; right click blocks.
- The hero has 5 hearts, 1 s of safety after a hit, and hurt and death animations. The game-over screen comes after the death animation, and R restarts.
- The `Enemy` base class handles chasing, attacking, getting hurt and dying. The first enemy is the `Goblin`, a fast melee enemy.
- `Spawner` places enemies just outside the camera view.
- `OperationCenter`:
  - handles projectile hits;
  - stops characters from overlapping;
  - removes dead objects;
  - draws characters sorted by depth.
- The HUD shows hearts, the weapon, a timer and the controls.
- F1 makes the hero invincible.

### Phase 3: enemy types and difficulty (`6e9ed71`, `6609868`, 2026-12-18)
- **Skeleton:** slow. It raises a shield that blocks hits from the front, but hits from behind get through.
- **Mushroom:** keeps its distance and shoots slow spores that pop where they land.
- **Flying eye:** circles the hero and shows an aim line before it fires a laser. You can dodge the laser or block it with the sword.
- The `Effect` base class, with `SpriteEffect` and `Spark`.
- Difficulty curve:
  - Enemy types join at 0:30, 1:00 and 1:30.
  - Spawning speeds up from every 1.5 s to every 0.5 s, and the number of enemies alive goes from 40 to 70 at most.
  - Enemy HP grows with time.
- The weapon switch moved to **F**. Unaimed arrows now scatter by up to 7°, so aiming makes them accurate.

### Phase 4: EXP, upgrades and pause screen (`ab1971f`, 2026-12-19)
- **Drops:** enemies drop EXP gems (1–3 EXP, by enemy type), and 5% of kills also drop a heart. Drops fly to the hero when it is near.
- **Levels:** `Experience` tracks the level, and the HUD shows an EXP bar.
- **Upgrades:**
  - Each level up pauses the game and offers 3 of the 11 upgrades.
  - There are stat, bow and sword upgrades. Two examples: Mirror Guard sends blocked shots back, and Sword Wave adds a piercing wave to each slash.
  - An upgrade at its maximum level leaves the pool.
- **Pause screen:** lists the upgrades taken and the hero's stats.
- **Multishot:** when aiming, the first arrow flies exactly on the aim line, and the extra arrows fan out.

### Phase 5: the Skeleton King (`a8b36ac`, 2026-12-20)
- **Arrival:** at 4:57 a summoning circle opens, and at 5:00 the Skeleton King comes out of it. Normal spawning stops for the fight.
- **The boss:** 6000 HP, with three attacks:
  - a slash, with a red warning fan on the ground;
  - barrages of dark orbs;
  - meteors that land on red warning circles and cannot be blocked.
- **At half HP:**
  - It roars and calls a ring of enemies around the hero.
  - It sends healers that restore its HP.
  - It attacks more often from then on.
- **Results:** beating the boss shows VICTORY, and dying shows GAME OVER. The result screen shows the time, level and kills.
- **HUD:** shows the boss HP bar and the warnings.
- **Debug view:** key 5 spawns a healer.
- **F2** jumps the clock to 4:50.

### Phase 6: menu, potions, ultimates and sounds (`eb31d3c`, 2026-12-20)
- **Main menu:** Start Game, How to Play and Quit.
- **How to Play:** three pages covering the controls and goal, items and ultimates, and enemies.
- **Potions:** 2% of kills drop one: Haste, Invincible or Fury. Active potions show on the HUD, around the hero and on the pause screen.
- **Ultimates:** made by the virtual `Weapon::create_ultimate()`.
  - Bow, Arrow Rain: for 3 s, arrows fall on a circle that follows the mouse.
  - Sword, Whirlwind: a 3 s spin that hits everything around the hero; the hero cannot be hurt meanwhile.
- **Sounds:** 15 effects made by `tools/make_sounds.py`, plus background music.

### Polish (2026-12-21)
- **Potion sprite (`a1d1b92`):** potions use `potion_03f.png`. Haste and Invincible use blue and gold copies, recolored in code.
- **Golden bubble (`836055a`):** a golden bubble shows while the hero is invincible, from the potion, the Whirlwind or F1.

## Assets

- **Hero:** *Lucifer Warrior* by Baldur, distributed by Foozle, CC0 (see `Foozle_2DC0009_Lucifer_Warrior_Pixel_Art/Readme.txt`).
- **Monsters:** the *Monsters Creatures Fantasy* pack (`Monsters_Creatures_Fantasy/`).
- **Potion:** `potion_03f.png`.
- **From the course template:** fonts, background image, heart icon, game icon, `Arrow.wav`, `growl.wav` (also slowed down for the boss's roar) and the background music.
- **Our own:** the other sound effects, made by `tools/make_sounds.py`.
