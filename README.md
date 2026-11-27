<h1 align="center">🍞 Bread-Route</h1>

<p align="center">
  <em>A top-down 2D arcade driving game written in C with SDL2.</em>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/language-C-00599C?logo=c&logoColor=white" alt="Language: C">
  <img src="https://img.shields.io/badge/SDL-2.x-1E90FF" alt="SDL2">
  <img src="https://img.shields.io/badge/platform-macOS%20%7C%20Linux-lightgrey" alt="Platform">
  <img src="https://img.shields.io/badge/build-make-brightgreen" alt="Build: make">
  <img src="https://img.shields.io/github/last-commit/GXTHXM22/2D-GAME" alt="Last commit">
  <img src="https://img.shields.io/github/repo-size/GXTHXM22/2D-GAME" alt="Repo size">
</p>

---

## 📖 About

Your delivery truck's doors flew open and the bread spilled all over the road.
Drive back along the route, **dodge the oncoming cars**, and **collect the bread** before your boss finds out.

**Mission 1:** collect **100 bread** without crashing.

## 📸 Screenshots

<p align="center">
  <img src="screenshots/start.png" alt="Start screen" width="400">
  &nbsp;
  <img src="screenshots/game-over.png" alt="Game over screen" width="400">
</p>
<p align="center">
  <em>Start screen &nbsp;·&nbsp; Game over</em>
</p>

## 🎮 Controls

| Key | Action |
|-----|--------|
| `Enter` | Start the game / restart after a crash |
| `←` / `→` | Steer the truck |
| `Esc` | Quit |

## 🛠️ Requirements

- A C compiler (`cc`/`clang`/`gcc`)
- `pkg-config`
- SDL2, SDL2_image, SDL2_ttf, SDL2_mixer

**macOS (Homebrew):**

```sh
make deps
```

**Debian/Ubuntu:**

```sh
sudo apt install build-essential pkg-config libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev libsdl2-mixer-dev
```

## 🚀 Build & Run

```sh
make        # build ./game
make run    # build and launch
make clean  # remove the binary
```

The game loads its assets from the same folder as the executable, so it can be launched from anywhere.

## 📁 Project Structure

```
.
├── game.c            # game source
├── Makefile          # build script
├── road.png          # scrolling background
├── truck.png         # player truck
├── obstacle.png      # oncoming car
├── cars(1).png       # second car type
├── image.png         # bread collectible
├── arcade.ttf        # UI font
├── music.wav         # background music
├── sound.wav         # pickup sound effect
├── screenshots/      # README images
└── about/            # game lore
```

## ⚙️ Tuning

Gameplay constants live at the top of `game.c`:

| Constant | Meaning |
|----------|---------|
| `ROAD_SCROLL_SPEED` | how fast the road and objects move |
| `TRUCK_SPEED` | steering speed |
| `OBSTACLE_COUNT` | cars of each type on screen |
| `COLLECTIBLE_COUNT` | bread pieces on screen |
| `BREAD_GOAL` | bread needed to complete the mission |
