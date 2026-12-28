# Moving Train

A 2D computer graphics mini project in C++ and OpenGL (GLUT). A steam train arrives at a railway station below snow-capped mountains, waits at the red signal, and leaves on green, by day or by night.

**[Play it in your browser](https://gauthaminp.github.io/moving-train-opengl/)**

![The train arriving, stopping at the signal and leaving at night](docs/demo.gif)

| Day | Night |
| --- | --- |
| ![Day scene](docs/day.png) | ![Night scene](docs/night.png) |

## Controls

| Key | Action |
| --- | --- |
| `T` | Train arrives |
| `R` | Red signal: the train stops at the station |
| `G` | Green signal: the train departs |
| `D` | Day |
| `N` | Night |
| `Q` or `Esc` | Quit |

Right-clicking the window opens a menu with the same actions.

## Build and run

**macOS:** install the Xcode Command Line Tools (`xcode-select --install`). OpenGL and GLUT come with them.

**Linux (Debian/Ubuntu):** `sudo apt install build-essential freeglut3-dev`

**Windows (MSYS2 MinGW):** install `gcc`, `make` and `freeglut`.

Then:

```bash
make run
```

It has been built and run on macOS. The Linux and Windows settings in the Makefile are untested.

## How it works

- **Drawing:** everything is built from basic shapes (polygons, ellipses and thick lines) in [`src/draw.cpp`](src/draw.cpp), placed with an orthographic 1100 × 550 projection that scales with the window.
- **Scene:** [`src/scene.cpp`](src/scene.cpp) paints from back to front: sky, sun or moon, mountains, clouds, forest, station, platform and track.
- **Train:** [`src/train.cpp`](src/train.cpp) moves the train by elapsed time, so its speed doesn't depend on the frame rate. On red it follows the braking curve `v = √(2ad)` to stop just before the signal. If it is already too close to stop, it carries on. The wheels turn at the speed the train moves.
- **Day and night:** one value from 0 to 1 blends the sky, moves the sun and moon, and darkens every colour except things that give off light, such as the windows, the signal and the headlight.

`./moving-train --record DIRECTORY` plays a fixed demo and saves each frame as a PPM image in an existing directory. The images above were made from it.

The browser version in [`docs/`](docs) is a port of the same scene and train physics to JavaScript and WebGL, because browsers can't run GLUT programs directly. GitHub Pages serves it from that folder.

## Background

This is a rewrite of a mini project that a friend and I made during our bachelor's degree, after the original code was lost. The station scene and controls follow the [Moving Train CG Mini Project](https://www.youtube.com/watch?v=DjnPrJRdvPY) video by Wirelore. The mountains and extra trees come from our version, and the code here is newly written.
