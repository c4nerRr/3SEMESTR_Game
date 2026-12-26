# 3D Physics Sandbox

A third-semester C++20 project built with raylib. Aim at a ball and press **Space** to send it into a set of pins. Switch to the level editor to place objects, or run a benchmark to see how the simulation finds potential collisions.

## How it works

- [PhysicsWorld.cpp](PhysicsWorld.cpp) advances the simulation in fixed steps of 1/120 s. It handles rigid body motion, contact impulses, friction and collision events.
- [DynamicBVH.cpp](DynamicBVH.cpp) keeps a bounding volume hierarchy (BVH) between steps. The simulation can switch between updating this tree and rebuilding a tree from scratch.
- [Render.cpp](Render.cpp) checks the camera frustum and uses a low-resolution CPU depth buffer to estimate which objects are hidden.
- [WorldEditor.cpp](WorldEditor.cpp) uses mouse picking to place blocks and occluders, reposition the camera and move the target. [LevelManager.cpp](LevelManager.cpp) handles map files.

## Try the collision benchmark

Press **F6** to run both BVH methods on a 16 × 16 grid of boxes. The first scenario moves 8 boxes. The second moves all 256. Each run skips 120 warm-up steps and reports averages over the next 600 steps.

Compare both the elapsed time and the number of candidate pairs in the log. A candidate pair still needs a detailed collision test. The dynamic tree expands each box by 0.1 units on each side to avoid frequent updates. The grid leaves only 0.1 units between adjacent boxes, so even stationary neighbours can become candidates. This makes the benchmark particularly sensitive to the padding.

## Controls

| Input | Action |
| --- | --- |
| W, A, S, D / Q, E | Move the camera / descend or ascend |
| Middle mouse button + drag | Look around |
| F12 | Reset the camera |
| Space | Apply an impulse to the ball under the cursor |
| Left Shift | Log statistics and switch BVH methods |
| F6 | Run the BVH benchmark |
| F1 | Toggle the level editor |
| 1–5 in the editor | Select a small block, large block, camera, target or occluder |
| Left / right click in the editor | Apply the selected tool / remove a block or occluder |
| F2 / F3 in the editor | Save or load the static block layout in `level.map` |
| F5 in simulation mode | Reload `config.txt` |

## Build and runtime files

Use CMake 4.0 or newer, Git and a C++20 compiler. CMake fetches raylib from its `master` branch by default. The first configuration needs network access unless you supply a local checkout.

1. Place [config.txt](config.txt) next to `CMakeLists.txt` before configuring.
2. From the project root, run the following commands.

```sh
cmake -S . -B build
cmake --build build
```

The executable is named `1_SEMESTR`. Use the project root as the working directory so relative paths resolve correctly. Saving a level overwrites `level.map`.

**Known limitation:** This coursework prototype expects a separate enemy model at `cmake-build-debug/model/samurai.obj` with its material and textures. The model files are missing from this revision. The build can complete without them, but the enemy model requires those files at runtime.
