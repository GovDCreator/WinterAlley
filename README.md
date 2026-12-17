# Winter Alley - Victorian London chase

A real-time C++17 / OpenGL 3.3 core game scene. You chase a shadowy gentleman in a top hat along a foggy street.
He turns into a pitch-dark alley whose only light is a burning oil drum. Henchmen are hiding behind barrels, crates and
corners and lean out to shoot at you; shoot them down, push through to the road at the far end, and watch him
climb into an early motorcar and drive off. The scene ends there.

Everything (geometry, textures, characters, car, particles, lighting, shadows, HUD and its pixel font) is built in
C++ and GLSL. No image, model, sound or font files are needed.

## Build

You need a C++17 compiler, CMake 3.16+ and git.

```bash
cd WinterAlley
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/WinterAlley          # Windows: build\Release\WinterAlley.exe
```

GLFW and GLM are used from your system if installed, otherwise CMake downloads them. GLAD is generated automatically
(needs Python 3); to avoid that, generate it once on https://glad.dav1d.de (gl 3.3 core) and unzip into `third_party/glad`
(see `third_party/glad/README.txt`).

Arch Linux: `sudo pacman -S --needed base-devel cmake git python mesa glfw glm`
Ubuntu/Debian: `sudo apt install build-essential cmake git python3 xorg-dev libgl1-mesa-dev`

## How the level plays

1. **Chase.** You start on a street, a few metres behind the man. A diamond marker with the distance shows where he is
   (he is a black silhouette, hard to see in the dark). He runs flat out but never gets more than about 18 m ahead.
2. **The alley.** He turns in at the alley mouth and runs down it. Seven henchmen are hiding: one just inside the mouth,
   then behind a barrel, the crates by the fire, spare barrels, a barrow, and two sets of crates near the end.
   When you get close they lean out and shoot in short bursts, then duck back. Their muzzle flashes light up the alley, so look for them.
   Kill them with the Colt: every registered body shot or headshot takes down a henchman with one bullet. Cover still blocks shots.
3. **Pick-ups.** Fallen henchmen drop a box of ammunition (+6 rounds) or a tonic bottle (+35 health). Both glow faintly.
   Walk over them to collect.
4. **The road.** The man waits by an 1890s motorcar at the far end. When you come within about 13 m (or reach the road) he
   climbs in, the engine starts, the lamps come on and the car drives away into the fog. "THE END" appears.
5. **Dying.** If your health reaches zero you see "YOU DIED". Press ENTER to restart the scene.

## Controls

| Input | Action |
| --- | --- |
| W A S D | walk (with a first-person head-bob) |
| Mouse | look around |
| **Left click** | **fire the Colt Navy revolver** |
| **Right button (hold)** | **aim down the sights** |
| **R** | **reload** - fills the cylinder (6 chambers) from your spare rounds (30 at the start); an empty click reloads automatically |
| Shift | sprint |
| ENTER | restart after dying or at the end |
| F / H / B / T | free-fly debug camera / head-bob / bloom / shadows on-off |
| - / = and [ / ] | exposure and fog density (hold) |
| J / K | decrease / increase ambient light (hold) |
| ESC | quit |

HUD: crosshair (opens up when moving or shooting, only a dot when aiming), hit marker, **health bar** (bottom left),
six brass rounds plus the spare-round count (bottom right), objective text (top), "PRESS R TO RELOAD" prompt, reload bar,
red flash when you are hit, red screen edges when health is low.

## Lighting

The alley uses cool hemispheric ambient lighting and soft blue moonlight for visibility, with localized warm light from the burning drum and brief flashes from gunshots. Hold J or K to adjust ambient fill independently of the fire and exposure. Gas lamps stand only on the
two streets at either end (short range, so they do not spill into the alley), and the car carries two lamps.
The fire casts soft real-time shadows that dance with the flicker - also from the man, the henchmen and the car.

To make the streets as dark as the alley, delete the three `addPostLamp(...)` calls in `Scene::buildStreets()`.

## Source map

| Area | Files |
| --- | --- |
| Alley, streets, Victorian houses, props, bullets-vs-world | `src/scene/Scene.*` |
| The story: chase AI, henchmen, pick-ups, car sequence, objectives | `src/game/Game.*` |
| People and car models | `src/game/Character.*`, `src/game/Car.*` |
| Revolver, recoil, reload, ammo | `src/weapon/Weapon.*` |
| Bullet flashes, smoke, sparks, bullet holes | `src/effects/ImpactSystem.*`, `src/effects/Decals.*` |
| HUD and pixel font | `src/hud/Hud.*`, `src/hud/Font.inc` |
| Snow, fire, fog, post-processing | `src/effects/*` |
| Rendering, shadows | `src/render/*`, `assets/shaders/*` |

## Tuning

- **Difficulty:** `Game.cpp` - enemy damage (`damagePlayer(rnd(8, 13))`), accuracy (`spread` in `enemyFire`), trigger distance (14 m),
  burst size and timings in `updateEnemies`; player damage to enemies (40 / 100) in `playerShot`; tonic amount and rounds per box in `updatePickups`.
  Starting spare ammo: `Weapon::kStartReserve`. Reload time: `Weapon::kReloadTime`.
- **The chase:** the man's speed (4.6 m/s) and lead distance in `Game::updateFigure`; path points in `Game::reset`.
- **Darkness:** `moonColor`, `ambientSky` in `src/render/Renderer.h`; fire strength in `Scene::buildBarrel`.
- Gun position and recoil: `Weapon.cpp`. Shadow quality: `shadowMap_(1024)` in `Renderer.cpp`.
- Low frame rate: press T (shadows off), lower `SnowSystem(count)`, or set `samples_` to 2 in `PostProcessing.cpp`.

## Note on testing

This code was written without a GPU or the GLFW/GLM/GLAD libraries, so it has not been compiled or run by me. If your
compiler or a shader reports an error, send me the message and I will fix it. Dark levels, enemy accuracy, chase speed and
gun position were chosen by calculation, not by play-testing, so expect to adjust them.

### Combat visibility update
- Burning drum moved 0.75 m toward the left wall; fire light and collision geometry follow its position.
- Shorter, narrower flames, fewer sparks and lighter, shorter-lived barrel smoke.
- Reduced additive flame brightness and default bloom strength; permanent barrel light intensity retained.
- Nearby henchman's hiding position adjusted slightly toward the clear lane; normal cover behavior retained.

## Audio update

Audio uses miniaudio 0.11.23, downloaded at configure time if not already present in `third_party/miniaudio/`. The first configuration needs internet access. The game uses one engine for its lifetime; unavailable audio devices are nonfatal. Fire crackling and enemy shots are positional; player shots, reload, empty chamber, footsteps, pickups and hurt sounds are one-off effects. WAV assets are original procedural approximations, not recordings. Previous lighting and one-shot gameplay are retained. Audio playback and full compilation have not been verified in the packaging environment.
