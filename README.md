# Finn the Cat — SDL2 Platformer

A cozy 2D platformer written in C (SDL2) featuring Finn, a gray tuxedo cat. Clean, modular architecture with a modern-feeling UI and interactives.

## Features
- Smooth platforming: gravity, jump, coyote time, jump buffer
- Camera: smoothing, look-ahead, subtle screen shake
- Parallax background layers
- Level content: static/moving platforms, toggle platforms + switch, falling platforms, door
- Collectibles and hazards: coins, gems, springs, spikes, saws
- Enemies with stomp logic
- Health with invincibility flicker; health pickups
- Checkpoints and restart; simple goal to win
- Title screen, pause overlay, fade transitions, styled HUD with heart/coin icons

## Build (macOS/Homebrew)
- Dependencies: `brew install sdl2 sdl2_image sdl2_ttf`
- Build: `make clean && make`
- Run: `./finn_platformer`

If `assets/finn.png` is missing, a placeholder Finn sprite is generated.

## Controls
- Left/Right or A/D: Move
- Space or K: Jump
- P: Pause
- R: Restart (after win/death)

## Repo layout
- `include/` public headers
- `src/` modules: `core/`, `assets/`, `level/`, `physics/`, `input/`, `systems/`, `render/`

## Next steps
- Generated vector-style textures for spikes/saws/switches
- Simple particle system and sound effects
- Multiple levels & loader, title menu
# Finn the Cat - Simple 2D Platformer (C + SDL2)

A tiny Mario-like platformer written in C using SDL2. The hero is Finn, a gray tuxedo cat. Arrow keys or A/D to move; Space to jump. Sprite art is a simple 32x32 sheet.

## Requirements
- macOS
- Homebrew
- SDL2, SDL2_image, SDL2_ttf

Install dependencies:

```sh
brew install sdl2 sdl2_image sdl2_ttf
```

## Build & Run

```sh
make
make run
```

If the window is blank or Finn is missing, ensure `assets/finn.png` exists. A placeholder will be created on first run instructions below.

## Assets

Place a `32x32` per-frame sprite sheet at `assets/finn.png` with:
- Row 0 frames in order: 2 idle frames, 6 run frames, 1 jump frame.
- Each frame 32x32 pixels. The game scales Finn by 2x when drawing.

Alternatively, you can generate a placeholder Finn sprite with simple shapes (not pretty but functional). See below.

## Placeholder sprite generator (optional)
If you don't have a sprite sheet, create a quick placeholder at `assets/finn.png` by running the helper:

```sh
./tools/make_placeholder.sh
```

This will generate a very simple gray tuxedo cat strip with 9 frames.

## Controls
- Left/Right or A/D: Move
- Space: Jump
- Esc / Window close: Quit

## Notes
- Collision uses AABB with separate axis resolution.
- Physics is simple with a constant gravity and fixed jump velocity.
- The game renders basic platforms as filled rectangles.

## License
This example is provided for learning purposes. Replace art with your own.
