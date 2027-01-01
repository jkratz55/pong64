# Pong64

A C++17 starter for Nintendo 64. Press **A** or move the teal paddle up or
down to serve. The ball starts at center and travels toward either side at
a random angle. Return the ball with the teal paddle. The orange paddle
stays in the center and can also return the ball.

## Build and run

Start OrbStack or Docker Desktop. From the project directory, run

```sh
make
```

Open `pong64.z64` in [ares](https://ares-emu.net/) and map controller 1's D-pad
and A button. The analog stick also moves the paddle. After a miss, the other
player scores and the ball returns to center. Each score appears above its
half of the court in the paddle's color. Press A or move the paddle to serve
again. Holding either control starts the next serve immediately.
After changing the code, run `make` again and reload the ROM.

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
2. On the first paddle movement or A press, `try_serve()` uses the current
   timer value as a random seed. This lets player timing vary the opening
   even when an emulator boots identically. Holding the button has no effect
   on a moving ball.
3. [game.cpp](src/game.cpp) updates the positions stored in [game.hpp](src/game.hpp).
   At 150 pixels per second, a tenth of a second moves the paddle 15 pixels.
   Moving up subtracts from Y because the origin is at the top left.
   A wall reverses the ball's vertical velocity. A paddle reverses its
   horizontal velocity if the ball and paddle overlap vertically at the
   instant the ball reaches the paddle's front face. Once the ball is fully
   off-screen, the opposite player scores. Only the ball resets.
4. Back in `main.cpp`, `draw()` sends rectangles to the N64 graphics processor.
   For each score, `draw_digit()` turns each `#` in a 3×5 digit into a 2×2
   pixel rectangle. The display shows the completed frame while the next one is drawn.

## First experiments

- Change `paddle_speed` in [game.cpp](src/game.cpp). Predict how far the paddle
  will move in half a second, then check your prediction in [game_test.cpp](tests/game_test.cpp).
- Step through `test_wall_bounces()` in [game_test.cpp](tests/game_test.cpp).
  Watch what happens when the ball moves six pixels past the top wall.
  Where would it end up if you reflected those six pixels back into the court?
- In `test_paddle_collisions()`, compare the two moving paddle cases. Set a
  breakpoint in `move_ball_horizontally()` and inspect `ball_y` and `paddle_y`
  at contact. Why does the same paddle movement return only one of the shots?
- Try a starting score of 12 for `blue_points` (left) and 7 for `red_points`
  (right). How does `draw_score()` keep both numbers centered?
