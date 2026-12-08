# Physarum Engine

A real-time slime-mould (*Physarum polycephalum*) simulation in C++17 and OpenGL.
*Physarum* has no brain, yet it finds efficient networks between food sources; it famously
recreated the layout of the Tokyo rail network. This engine copies the idea with 10,000 simple agents
that leave pheromone trails, sense them, and steer, so they find their way between a home nest and food
sources, even through a maze loaded from an image.

![Physarum Engine demo](docs/demo.gif)

▶ **[Watch the demo video](https://drive.google.com/file/d/1Hm6wNT6pz_vznRvpwl3ZpQ16LivtKZy4/view?usp=drive_link)**: agents finding paths between home and food.

## What it does

- **Agents:** each agent has three sensors (left, front, right) and turns toward the strongest pheromone.
- **Trails:** a 900×900 grid where pheromone spreads (3×3 blur) and slowly fades each frame. Two buffers are swapped every step.
- **Two kinds of pheromone:** agents looking for food lay a **red** trail, and agents carrying food home lay a **green** one. Each kind follows the other's trail, so paths between home and food grow stronger.
- **Food and home:** four food zones in the corners and a home zone in the centre. An agent that reaches food turns around and heads home, then goes back out again.
- **Maze maps:** pass a 900×900 image on the command line. Dark pixels become walls, and agents treat walls as repelling.
- **Data-oriented design:** all grids are flat 1D arrays (`y * WIDTH + x`), so memory is read in order and the cache is used well.
- **Rendering:** the trail grid is uploaded as an RGB texture and drawn with a small GLSL shader.

## Build

Requirements: CMake 3.10 or newer, a C++17 compiler, OpenGL 3.3, and GLFW 3.
GLAD and `stb_image` are already included in the repo.

**Linux (Ubuntu/Debian)**

```bash
sudo apt install build-essential cmake libglfw3-dev libgl1-mesa-dev
cmake -B build -S .
cmake --build build --config Release
```

**Windows (MSYS2 UCRT64)**

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-glfw
cmake -B build -S . -G "MinGW Makefiles"
cmake --build build
```

## Run

```bash
./build/PhysarumEngine                  # open field, no walls
./build/PhysarumEngine maps/maze.png    # load the maze
```

**Making your own map:** a 900×900 grayscale PNG. Pixels darker than 50 become walls, and everything else is open space.
Keep the corners (around 50 px in) and the centre clear, because that's where the food and home zones are placed.

## Project layout

```
main.cpp              simulation loop: diffuse → move/sense/deposit → render → swap
include/Agent.hpp     agent sensing, steering, food/home state, terrain types
include/ImageMapper.hpp  loads a map image into the terrain grid (stb_image)
include/Engine.hpp    GLFW window, shaders, texture upload
maps/                 sample maze
```

## Progress

Built step by step over four weeks. Each milestone is tagged:

| Tag | What was added |
|---|---|
| `v0.1-window` | OpenGL sandbox, first shape on screen |
| `v0.2-render` | render engine and a revolving swarm of agents |
| `v0.3-steering` | agent sensing and steering, trail spreading with two buffers |
| `v1.0-terrain` | split into separate files, maze maps, red/green pheromones, food and home behaviour |

## Acknowledgements

Built during **The Physarum Engine**, an ACA Summer Project 2026 run by the
Association of Computing Activities (ACA), IIT Kanpur. Thanks to the project mentors.

Based on the agent model in
Jeff Jones, "Characteristics of pattern formation and evolution in approximations of Physarum transport networks" (2010).
Uses [GLAD](https://github.com/Dav1dde/glad), [GLFW](https://www.glfw.org/) and [stb_image](https://github.com/nothings/stb).
