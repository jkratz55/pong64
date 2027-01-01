# Pong64

A C++17 starter for Nintendo 64. Move the teal paddle with controller 1's
D-pad or stick. The ball and orange paddle start still so you can add the rules.

## Build and run

Start OrbStack or Docker Desktop. From the project directory, run

```sh
make
```

Open `pong64.z64` in [ares](https://ares-emu.net/) and map controller 1's D-pad
to your arrow keys. After changing the code, run `make` again and reload the ROM.

The first build downloads the [Reality Development Kit](https://github.com/n64brew/realitydevkit)
and caches it in a local Docker image named `pong64-sdk`. The Dockerfile pins
the compiler and SDK versions. If you already have a native RDK installation,
setting `N64_INST` to its root directory lets Make use it directly.

Run `make test` to check the game logic with your Mac's C++ compiler. This
works without Docker or an emulator. `make clean` removes the ROM and `build/`.

## Work in CLion

Open the root [CMakeLists.txt](CMakeLists.txt) as a project. If you already
opened this folder, right-click `CMakeLists.txt` in the Project pane and
choose **Load CMake Project**. Use the default Mac toolchain.

- Run or debug **game_test** to step through `update()` on your Mac.
- Build **rom** to produce `pong64.z64` with the same Makefile as `make`.
- **n64_check** lets CLion understand `main.cpp` and check it with Clang.
  This target only produces intermediate code. Use **rom** to play your changes.

On a fresh checkout or after changing SDK versions, run `make sdk-headers`
in the project directory and reload CMake. This copies the N64 headers from
Docker into `.rdk/include` for code completion. A native RDK installation
uses the headers under `N64_INST` directly.

## Follow one frame

1. [main.cpp](src/main.cpp) waits for a screen buffer, measures elapsed time,
   and reads the controller.
2. [game.cpp](src/game.cpp) updates the positions stored in [game.hpp](src/game.hpp).
   At 150 pixels per second, a tenth of a second moves the paddle 15 pixels.
   Moving up subtracts from Y because the origin is at the top left.
3. Back in `main.cpp`, `draw()` sends rectangles to the N64 graphics processor.
   The display shows the completed frame while the next one is drawn.

## First experiments

- Change `paddle_speed` in [game.cpp](src/game.cpp). Predict how far the paddle
  will move in half a second, then check your prediction in [game_test.cpp](tests/game_test.cpp).
- Give the ball a horizontal velocity of 80 pixels per second. Write a test
  that expects it to move 20 pixels in 0.25 seconds. Run the test before and
  after implementing the movement in `update()`.
- Add vertical motion and wall bounces. Remember that `ball_y` is the top
  of the ball. Which coordinate should you check against `court_bottom`?
- Then try paddle collisions, a second controller, and scoring.
