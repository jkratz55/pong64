# Pong64

A small C++17 game for the Nintendo 64, built one rule at a time. You play
the teal paddle on the left. The computer plays the orange paddle on the right.
Keep the ball in play long enough and the computer slows down.

This tutorial assumes you can program and have never written a game. We'll
start with a screen full of stationary rectangles and end with two moving
paddles trying to hit a moving ball. One question will take us all the way
from reading a controller to solving for time. **When the ball and paddle
both move during a frame, which positions decide whether they hit?**

[Play or test](#play-or-run-the-tests) · [Set up CLion](#set-up-clion) ·
[Follow the tutorial](#how-to-follow-the-build) ·
[Run one shot on your Mac](#reproduce-a-shot-without-the-emulator)

## Play or run the tests

Run commands from the repository root. On a Mac you'll need Make and a C++17
compiler, both available with the Xcode Command Line Tools.

**To play**, start OrbStack or Docker Desktop and run

```sh
make
```

The first build needs an internet connection to fetch the Nintendo 64
development tools and a Docker engine that can run `linux/amd64` images.
Open the resulting `pong64.z64` in [ares](https://ares-emu.net/). Map the
D-pad, analog stick and A button on controller port 1.

| Control | What happens |
| --- | --- |
| A | Serve from the center without moving the paddle |
| D-pad up or down, or vertical stick movement | Move the left paddle and serve if the ball is waiting |
| Release the controls | Stop the paddle and let the rally continue |

A **rally** lasts from the serve until someone misses and the ball leaves the
screen. The other player earns a point. Release the controls before a miss to
see the ball wait at center. Hold a direction or A and it serves again on the
next frame. Play continues without a winning score. After an edit, run `make`
again and reload the ROM in ares.

**To study the rules**, you can start immediately with a local compiler.
This path works without Docker, an emulator or a controller.

```sh
make test
```

Look for `Game tests passed.` The tests can run a quarter second of a rally
in a single function call. We'll use that ability to examine shots that would
be hard to reproduce with a controller.

## How to follow the build

The first commit already had a court, a game loop, a movable left paddle and
tests. The ball and the right paddle just sat there. Each subsequent change
answered a question that came up while playing or testing.

| Step | Question | Git revision |
| --- | --- | --- |
| 1. [Build for two machines](#build-for-two-machines) | How can a Mac run tests for an N64 game? | `64a0b19` |
| 2. [Describe the court](#describe-the-court) | What information does a frame need? | `64a0b19` |
| 3. [Give the state a lifetime](#give-the-state-a-lifetime) | Who owns the game and who can change it? | `64a0b19` |
| 4. [Draw the first frame](#draw-the-first-frame) | How do numbers become pixels? | `64a0b19` |
| 5. [Move the player](#move-the-player) | How do we turn input and time into distance? | `0bbddf0`, `0f197b3` |
| 6. [Move the ball and bounce off walls](#move-the-ball-and-bounce-off-walls) | Which component of velocity changes? | `f14205a` |
| 7. [Vary the serve](#vary-the-serve) | Can the direction change while the speed stays the same? | `80c2775` |
| 8. [Find the instant of contact](#find-the-instant-of-contact) | Did the paddle get there in time? | `186d872` |
| 9. [Score and reset](#score-and-reset) | Which state survives a point? | `a49fe00` |
| 10. [Draw the score](#draw-the-score) | How do we keep the score centered as it grows? | `92db936` |
| 11. [Give the computer a turn](#give-the-computer-a-turn) | How can the computer play well and still lose? | `4c10c27` |
| 12. [Debug a rally](#debug-a-rally) | How can we prove what happened between frames? | Current tests |

The examples use the current code and speeds unless marked as historical.
With the Git history available, try these commands to read the original
header and then the patch that introduced paddle collisions. Both leave
your working tree alone.

```sh
git show 64a0b19:src/game.hpp
git show 186d872 -- src/game.cpp tests/game_test.cpp
```

## Build for two machines

Start by separating the **simulation** (what happened in the game) from the
**platform** (where input, time and pixels come from). There are two programs
in this repository. Each supplies its own `main()` and calls the same rules.

```text
N64 controller + clock  →  src/main.cpp         →  draw on the N64
                                ↕
                        src/game.hpp + src/game.cpp
                                ↕
chosen input + duration →  tests/game_test.cpp  →  check results on the Mac
```

| File | What to look for |
| --- | --- |
| [src/game.hpp](src/game.hpp) | Court dimensions, `Direction`, `Game` and the functions callers can use |
| [src/game.cpp](src/game.cpp) | Serving, motion, collisions, scoring and computer decisions |
| [src/main.cpp](src/main.cpp) | The only game file that includes `<rdk.h>` and talks to console hardware |
| [tests/game_test.cpp](tests/game_test.cpp) | Small scenes with known starting conditions and expected outcomes |

### From source to a running program

A C++ compiler processes each `.cpp` file with the headers it includes.
The result of preprocessing one source file is called a **translation unit**.
`#include "game.hpp"` makes the declarations visible to both programs.
`#pragma once` prevents repeated inclusion of that header within one unit.

For example, the declaration of `update` tells the compiler which arguments
are legal at a call site. Its definition in `game.cpp` supplies the body.
The compiler produces object code for each unit and the **linker** connects
calls to their definitions. Forget to include the header and the compiler
may never recognize the name. Forget to link `game.cpp` and the linker can
report an undefined symbol even though the call compiled.

The [Makefile](Makefile) builds two different outputs.

- `make test` compiles `src/game.cpp` and `tests/game_test.cpp` with the host
  compiler. `-std=c++17` selects the language version, `-Isrc` lets the test
  find `game.hpp`, and `-Wall -Wextra -pedantic` enable diagnostics. Make
  runs the resulting `build/game_test`.
- `make` defaults to `make rom`. A **cross-compiler** runs on one machine
  and emits instructions for another, here the N64's MIPS processor. The
  SDK's `n64.mk` provides the rules to compile `build/main.o` and
  `build/game.o`, link them with the runtime and libraries into
  `build/pong64.elf`, and package the program as `pong64.z64`. That last
  file is the cartridge image the emulator loads.

### Dependencies and the .rdk directory

If you're used to Cargo, Go modules or Maven, it helps to separate three
jobs. The **toolchain** supplies a compiler, linker and standard library.
A **build system** like Make describes which files and commands produce
a target. A **package manager** like Conan or vcpkg can fetch and version
third-party libraries. C++ projects mix and match these tools. When adding
a library to a console game, check that it can build for the target. A
library compiled for the Mac cannot be linked into a MIPS executable.

Here `<algorithm>`, `<cmath>` and `<random>` come with the C++ standard
library. The [Reality Development Kit (RDK)](https://github.com/n64brew/realitydevkit)
supplies console-specific headers, libraries and build rules. This project
pins the cross-compiler image by digest and the SDK source by Git revision
in the [Dockerfile](Dockerfile). That gives the two pieces explicit versions
without a separate dependency manager.

When `N64_INST` is unset, Make prepares a cached Linux AMD64 image named
`pong64-sdk`. It mounts this directory at `/project` and runs `make rom`
inside the container. There `N64_INST` points at the installed SDK, so the
same Makefile takes its other branch and loads `n64.mk`. The mount explains
why the ROM appears back in your project. A native RDK installation can
take that branch directly by setting `N64_INST` to its root.

### Set up CLion

1. For the Docker setup, run `make sdk-headers` once from the root and
   again after changing SDK versions. This copies the target headers into
   `.rdk/include` so your editor can see them. The ROM build uses the SDK
   inside Docker. With a native SDK, let CLion see `N64_INST` instead.
2. Open the root [CMakeLists.txt](CMakeLists.txt) as a project with the
   default Mac toolchain. If the directory is already open, right-click
   `CMakeLists.txt` and choose **Load CMake Project**. Reload CMake after
   exporting headers.
3. Pick **game_test** in a Debug profile. Break inside `pong::update` and
   start debugging. The first test sends `Direction::NONE` for `0.25f`
   seconds. Continue to the next call to see `Direction::UP`.

If CLion says a file doesn't belong to a target, first check that it loaded
the root CMake project. A target gives the editor a list of sources, include
paths, definitions and compiler options. The three targets serve different
purposes.

| Target | Purpose |
| --- | --- |
| `game_test` | Build and debug the host executable from the tests, `game.cpp` and `game.hpp`. CTest registers it as `game`. |
| `n64_check` | Give `main.cpp` its N64 compiler settings. With Clang this emits LLVM bitcode for a MIPS target using a 32-bit ABI. Build it explicitly to check the file. |
| `rom` | Invoke `make rom` from the project root to build the playable game. |

If only `rdk.h` is unresolved, check for `.rdk/include/rdk.h` and reload
CMake. The small [Clang compatibility header](cmake/rdk-clang.hpp) gives a
boot variable consistent C linkage when Clang reads the SDK. The real ROM
build uses the SDK's GCC toolchain.

To reproduce the editor checks in a terminal with CMake 3.20 or later and
Apple Clang, run these after making the headers available.

```sh
cmake -S . -B cmake-build-tutorial -DCMAKE_BUILD_TYPE=Debug
cmake --build cmake-build-tutorial --target game_test n64_check
ctest --test-dir cmake-build-tutorial --output-on-failure
```

The [.gitignore](.gitignore) keeps generated headers, build products, ROMs,
editor settings and local caches out of source control. Check in the recipes
and source that recreate them. `make clean` removes `build/` and `pong64.z64`.
The editor headers and separate CMake build directories survive.

## Describe the court

Open [game.hpp](src/game.hpp). Imagine pausing the game and covering the
screen. What numbers would you need to draw it again? The court and paddle
sizes are fixed. Each paddle can only move vertically, so one Y coordinate
per paddle is enough. The ball needs both X and Y.

The screen is 320 pixels wide and 240 high. The origin is the **top left**.
X increases to the right and Y increases **down**. Each position names the
top-left corner of a rectangle, including the square we call the ball.

```text
(0,0) ───────────────────── X increases →                  x = 320
  │             0                              0
  │   ──────────────────────────────────────────────────   top wall
  ↓                                                        y = 16
  Y                         ┊
  increases     ┌─┐         ┊                  ┌─┐         y = 102
                │ │         ■                  │ │         y = 116
                └─┘         ┊                  └─┘
              x = 24     x = 156             x = 290
                            ┊
      ──────────────────────────────────────────────────   y = 224
                                                           y = 240
```

Think of array slices. A rectangle covering `[x, x + width)` includes its
left edge and excludes its right edge. A six-pixel paddle starting at 24
covers columns 24 through 29. Its right edge is the boundary at 30. The
same convention makes `court_bottom = 224` the first row **outside** the
court. There are `224 - 16 = 208` playable rows.

| Object | Size | Initial top-left corner | Legal Y for its top |
| --- | --- | --- | --- |
| Left paddle | 6 × 36 | (24, 102) | 16 through 188 |
| Right paddle | 6 × 36 | (290, 102) | 16 through 188 |
| Ball | 8 × 8 | (156, 116) | 16 through 216 |

To center the paddle, put its midpoint at the court midpoint. The court
center is `(16 + 224) / 2 = 120`. Half a paddle is 18, so its top is
`120 - 18 = 102`. Subtracting half the ball's size from the screen center
`(160, 120)` gives `(156, 116)`.

**Try it.** Make the paddle 40 pixels tall on paper. Its starting top becomes
100 and its lowest legal top becomes 184. Notice how many bugs you avoid by
deriving both values from `paddle_height`.

### What has to survive a frame

Positions let us reconstruct the picture. To *continue* the game, we also
need the ball's two velocity components, the point totals and the computer's
return count. Two identical pictures can lead to different next frames if
one ball is moving left and the other right.

[`pong::Game`](src/game.hpp#L48) groups those changing values. In C++, a
`struct` can have methods as well as fields. Its members are public by
default. The initializers
inside `Game` mean that `pong::Game game;` starts a fresh game with centered
objects, zero velocities and zero counters.

- `namespace pong` groups the names we expose. `pong::Game` specifies which
  `Game` we mean. The unnamed namespaces in the `.cpp` files keep helpers
  like `box` and `y_after` local to their translation units.
- `constexpr` marks constants such as `ball_size` that can be evaluated at
  compile time. `const` also prevents reassignment here, but a `const float`
  like this frame's elapsed time can be computed at runtime.
- `2.0f` is a `float` literal. Dividing two integers would drop any
  fractional part before assigning to a float. Try centering a seven-pixel
  ball to see why that matters.
- The `///` and `///<` comments in the header document the interface. Read
  `@param` for inputs and `@post` for what should be true after the call.
  Tests can turn those statements into executable checks.

## Give the state a lifetime

Look near the bottom of [main.cpp](src/main.cpp). `pong::Game game;` is
**outside** `while (true)`. Each trip through the loop changes the same
object. Put that declaration inside the loop and every frame would begin
with a new scoreless game.

### Values, references and pointers

Read the two signatures side by side.

```cpp
void update(Game& game, Direction direction, float seconds);
void draw(const pong::Game& game);
```

`direction` and `seconds` are small values copied into `update`. The `&`
in `Game&` binds the parameter to the caller's object. Assigning to
`game.left_y` changes the paddle that `draw` will see. Passing `Game game`
by value would give the function its own copy, including a private score
that disappears on return. A `const Game&` lets the renderer inspect the
same object and prevents ordinary writes through that reference.

Here's the distinction that matters when writing tests.

```cpp
pong::Game game;
const pong::Game before = game;  // Independent snapshot
const pong::Game& view = game;   // Another name for the same object
pong::update(game, pong::Direction::UP, 0.25f);
// before.left_y is 102. Both view.left_y and game.left_y are 52.
```

A pointer parameter `Game* p` could also let a function mutate the game.
You would pass `&game` and access `p->left_y`. A pointer can hold
`nullptr` or be redirected to a different object. A reference must bind to
an object and cannot be reseated. Assigning `game = other` through a
reference copies the other game's contents into the original object.

The machine code for these two ways of passing an object can be very
similar. Choose the interface by what the caller may do. This update
requires a live game. The SDK call `rdpq_attach(frame, nullptr)` has a
genuinely optional second argument, a depth buffer. Neither a raw pointer
nor a reference by itself keeps an object alive. Using either after its
object is destroyed can leave you accessing invalid memory.

### Stack, heap and the N64 memory budget

Separate **how long an object lives** from **how a function reaches it**.

| Example | Storage and lifetime |
| --- | --- |
| `game` in `main` | Automatic storage, typically on the stack. It lives until the enclosing scope exits, which covers the whole loop. |
| `const ComputerMove computer` in `update` | A short-lived value for one call. The optimizer may keep some or all of it in registers. |
| `static constexpr char font` in `draw_digit` | Static storage duration. The same table is available on every call. |
| `auto* frame = display_get()` | A local pointer to a surface owned by the display system. The game does not free the pixels. |

Several functions can share access to a local object as long as it outlives
their use of it. Dynamic storage is useful for large buffers, data whose
size is discovered at runtime, or objects whose lifetime must be managed
independently of the creating scope. A container such as `std::vector` can
own dynamic storage even when the container itself is a local variable.

For example, if a different application needed a dynamically allocated game,
`auto owner = std::make_unique<pong::Game>();` from `<memory>` would give it
one owner. `pong::update(*owner, direction, seconds)` would still work.
Dereferencing gives access to the object, which binds to the same `Game&`.
The owner releases the allocation when destroyed. Pong64 needs no such
allocation for its game state.

The N64 has 4 MiB of main memory, or 8 MiB with the Expansion Pak. The
[SDK's heap implementation](https://github.com/n64brew/realitydevkit/blob/d9db60802f2cc22b00f6dbb0231e59898a147011/src/system.c#L49-L79)
leaves **64 KiB** at the top of memory for the main stack in this build.
All active calls share that budget. A large local array can overrun it.
It isn't a hardware-enforced boundary or a universal C++ limit.

Compare the sizes. `Game` has six floats and three integers, 36 bytes on this
build. One 16-bit screen needs `320 × 240 × 2 = 153,600` bytes, or **150 KiB**.
Even one such local pixel array would exceed the stack budget. The display
system manages two of them, totaling 300 KiB of pixel data.

## Draw the first frame

Start at [`main`](src/main.cpp#L115). `display_init` requests 320 × 240
pixels, 16 bits per pixel and two **framebuffers**. A framebuffer holds the
image to display. With two buffers the video hardware can show one complete
image while the game prepares another. This is **double buffering**.
`rdpq_init()` sets up the graphics command queue and `joypad_init()` starts
the controller subsystem.

For the first pass, imagine skipping all movement. These are the drawing
calls from the loop, with the timing and simulation left out.

```cpp
auto* frame = display_get();
rdpq_attach(frame, nullptr);
draw(game);
rdpq_detach_show();
```

1. `display_get()` waits for a buffer safe to draw into. `auto*` lets the
   compiler infer the pointer's type from that function's return type.
2. Attach the buffer as the destination for commands to the N64's **Reality
   Display Processor** (RDP). Drawing flat shapes in a known order lets us
   omit a depth buffer.
3. `draw` clears the background, selects fill mode and draws the court,
   paddles, scores and ball. Later shapes cover earlier ones. Drawing the
   ball last keeps it visible over the dashed center line.
4. `rdpq_detach_show()` schedules the buffer for display when the graphics
   work finishes. The CPU can continue without waiting inside this call.

Everything on screen uses the same primitive. `box(x, y, width, height)`
calls `rdpq_fill_rectangle(x, y, x + width, y + height)`. The fill color
stays active until changed. The top wall starts at `16 - 2 = 14` and covers
rows 14 and 15. The bottom wall starts at 224. The net is an eight-pixel
dash every 16 pixels. Changing the net's width has no effect on the ball
because the simulation never checks the net.

**Why clear the screen every time?** The buffer may still contain an older
picture. Redrawing the whole scene removes the previous ball and paddle
positions. Animation comes from presenting a succession of still pictures.

## Move the player

Read the [whole loop](src/main.cpp#L122) now. A **frame** is one pass through
this sequence in Pong64. The **time step** is the duration we ask the
simulation to advance.

```text
wait for a buffer → measure elapsed time → sample controller
        ↑                                         ↓
schedule display ← draw the new state ← try a serve, then update
```

### Measure time in seconds

Moving three pixels every frame would give you 180 pixels per second at
60 frames per second (FPS), but only 90 at 30 FPS. Instead, store a speed
in pixels per second and measure how long this frame represents.

```cpp
const auto now = get_ticks();
const float seconds = static_cast<float>(now - previous) / TICKS_PER_SECOND;
previous = now;
```

`previous` is initialized before the loop. Subtracting two timer readings
gives elapsed ticks. Divide by ticks per second and the ticks cancel,
leaving seconds. The cast happens **before** division so an interval
shorter than a second doesn't become zero through integer division. Taking
the reading after `display_get()` includes time spent waiting for a buffer.

This elapsed time is often called **delta time** or `dt`. Pong64 uses a
variable time step, updating once with the measured duration. To follow a
test, use the exact duration passed by the test. A quarter second is
deliberately large enough to make the arithmetic easy.

Another common approach is a **fixed time step**. Imagine accumulating
elapsed time and spending it on updates of exactly 1/60 second each.
A frame that took 1/30 second would run two updates before drawing once.
This decouples simulation frequency from drawing frequency and bounds the
distance an object can travel in one update at a given speed. We'll see
why that helps with collisions.

### Translate controls into a decision

`joypad_poll()` makes the latest controller sample available, then
`joypad_get_inputs(JOYPAD_PORT_1)` reads player one. `read_direction` accepts
up from the D-pad or a stick Y above 20. It accepts down from the D-pad or a
stick Y below −20. Ignoring stick readings from −20 through 20 creates a
**dead zone** so small movements near rest don't move the paddle. The stick
reports positive Y for up, while screen Y increases downward.

The first version passed `Input{up, down}` to the simulation. Two booleans
allow four combinations, but the paddle has only three possible actions.
`direction_from_input` resolves conflicts once at the input boundary.

| Up requested | Down requested | Result | Numeric value |
| --- | --- | --- | --- |
| No | No | `Direction::NONE` | 0 |
| Yes | No | `Direction::UP` | −1 |
| No | Yes | `Direction::DOWN` | +1 |
| Yes | Yes | `Direction::NONE` | 0 |

For example, hold the D-pad up and push the stick down. The two requests
cancel. A is independent because serving and moving can happen together.

### Turn a direction into a position

In [`update`](src/game.cpp#L124) the first movement calculation is

```cpp
const float left_velocity = static_cast<int>(direction) * paddle_speed;
```

An `enum class` scopes its names and requires an explicit conversion for
this arithmetic. Multiplying by −1, 0 or +1 gives a signed **velocity**.
The **speed** is the magnitude, here up to 200 pixels per second. Multiply
velocity by elapsed time to get **displacement**, the signed distance moved.

```text
velocity       = -1 × 200 px/s          = -200 px/s
displacement   = -200 px/s × 0.25 s     =  -50 px
new paddle top = 102 px + (-50 px)      =   52 px
```

This is the first upward movement in `test_paddle_movement`. At 60 FPS
the same paddle moves about 3.33 pixels per frame. At 30 FPS it moves about
6.67. In a tenth of a second, six frames at 60 FPS or three at 30 FPS
both give 20 pixels of unobstructed motion.

What if you hold up for two seconds from the center? The proposed top is
`102 - 200 × 2 = -298`. The shared helper `y_after` computes the position
and limits it in one expression.

```cpp
return std::clamp<float>(y + velocity * seconds, court_top, court_bottom - height);
```

`std::clamp` returns the nearest bound when a value falls outside the
interval and the value itself otherwise. `<float>` selects a common type
for the floating-point position and integer limits. With a paddle the
answer must be between 16 and 188. With a ball the upper limit becomes
216. Passing the height lets both objects use the same rule.

**Check your understanding.** The original paddle speed was 150 px/s.
Changing it to 200 left an old test expecting 37.5 pixels in a quarter
second. Work out the intended distance before changing the assertion.
Today the player can move up to 50 pixels in that time and a fresh computer
paddle can move up to 37.5. A failing test can reveal a changed design decision.

## Move the ball and bounce off walls

The player supplies a direction every frame. The ball needs to keep moving
when the controller is idle. Store its velocity in `Game` and change it on
events such as a serve or bounce. The first moving version used a fixed
velocity of `(+80, -200)`. The current version waits for a serve.

### Move on two independent axes

For a short interval with constant velocity and no collision, the whole
motion model fits in two equations. Here `vx` and `vy` abbreviate
`ball_horizontal_velocity` and `ball_vertical_velocity`.

```text
x(t) = start_x + vx × t
y(t) = start_y + vy × t
```

Try the setup from `test_diagonal_movement`. Give the centered ball a
velocity of `(+80, -40)` for 0.25 seconds. Its X becomes `156 + 20 = 176`.
Its Y becomes `116 - 10 = 106`. Moving the paddle up, down or leaving it
still gives exactly the same ball position in this example.

**Check the units when deciding which field to update.** Velocity times
seconds produces pixels, so add that result to position. Writing it back
into velocity would treat a distance as a speed on the next frame. If you
wanted to change velocity gradually, you would introduce acceleration in
pixels per second squared and multiply *that* by seconds.

The simulation keeps positions as floats. At 2 px/s a quarter second moves
the ball just half a pixel. Rounding away that fraction on every update could
leave the ball stuck. `test_fractional_movement_accumulates` compares four
quarter steps with one full second. Both advance X by 2 and Y by 1.
When `draw` passes the coordinates to `box`, C++ converts them to the
integer parameter types by truncating toward zero. The next update still
sees the fractions.

### Detect a wall and respond to it

**Detection** asks whether an object reached a boundary. **Response**
decides what happens next. A paddle stops at the court boundary. The ball
reflects. A horizontal wall blocks vertical motion, so only `vy` changes sign.

1. `y_after` computes the ball's new top and clamps it to `[16, 216]`.
2. At 16, check `vy < 0`. At 216, check `vy > 0`. These direction checks
   distinguish traveling into the wall from moving away.
3. If either test succeeds, negate `ball_vertical_velocity`. The next
   positive time step carries the ball back into the court.

Trace three rows from [`test_wall_bounces`](tests/game_test.cpp#L220).
Each advances 0.25 seconds.

| Start Y | Incoming vy | Proposed Y | Stored Y | Outgoing vy |
| --- | --- | --- | --- | --- |
| 27 | −40 | 17 | 17 | −40 |
| 26 | −40 | 16 | 16 | +40 |
| 20 | −40 | 10 | 16 | +40 |

The last row exposes a deliberate simplification. The ball needed only
four pixels to reach the wall. It tried to travel ten. We discard the
remaining six pixels on this axis. An exact reflection would spend the
remaining time moving back into the court and finish at Y = 22. That
difference matters again when we check a paddle hit during a long frame.

## Vary the serve

A fixed velocity makes every opening identical. We want a range of angles,
a consistent pace and a way to repeat any test. Start with two states that
can be inferred from the existing velocities.

```text
waiting (vx = vy = 0)  ── A or a direction ──→  in play
        ↑                                         │
        └──────────── point and reset ─────────────┘
```

This is a small **state machine**. [`try_serve`](src/game.cpp#L100) returns
immediately if there's no request or either component is nonzero. A successful
serve sets the velocity, and `update` advances the ball in the same frame.
Holding A cannot reroll a moving ball. The code checks the current input
level, so even a request to move against a wall can start a serve.

### Separate the seed from the rule

A pseudorandom generator starts from a number called a **seed**. Starting
it the same way produces a repeatable sequence. That helps tests but can
give an emulator a familiar opening if the game always seeds at boot.
`main` passes the low 32 bits of `now` to `try_serve`. Only the frame with
a valid serve request uses that seed, so the player's timing can change the
shot. Repeated shots are still possible.

Inside `try_serve`, `std::minstd_rand` is the engine. A **distribution**
maps the engine's output to the kind of value we want. Keeping the timer in
`main` lets a test supply a fixed seed such as `456` directly.

### Keep total speed constant

The two components of velocity form the legs of a right triangle. Its
hypotenuse is the ball's speed. Choosing each component independently
could make one serve much faster than another. Instead the code fixes
the squared speed and solves for the second leg.

```text
speed² = vx² + vy² = 80² + 200² = 46,400
speed  = √46,400 ≈ 215.41 px/s
|vy|   = √(46,400 - vx²)
```

1. Draw a horizontal magnitude from `[80, 200)` with
   `std::uniform_real_distribution<float>`.
2. Use `std::sqrt` to get the vertical magnitude. For a horizontal speed
   of 160, the result is `√20,800 ≈ 144.22`. Both components stay between
   80 and 200 in magnitude, so the ball always moves diagonally.
3. Use two draws from `std::bernoulli_distribution` as fair coin flips to
   choose the signs. For example, `(-160, +144.22)` travels down and left.

The horizontal magnitude is uniform. The resulting *angle* needn't be.
`test_serve_velocities` tries 100 fixed seeds and checks the component
bounds, squared speed, all four sign combinations and both steep and
shallow shots. This tests the gameplay constraints without hard-coding
one standard library's exact sequence of random floats.

## Find the instant of contact

Open [`move_ball_horizontally`](src/game.cpp#L58) beside
[`test_paddle_collisions`](tests/game_test.cpp#L261).
The right paddle was stationary when this rule was introduced. Start
with the left one and set the computer aside for a moment.

Imagine two photographs taken a quarter second apart. In the first the
ball is in front of the paddle. In the second it's behind it. Neither
photo shows the impact. A test for overlapping rectangles *only at the end*
can miss the entire paddle. This is called **tunneling**.

We know something useful about this court. The paddle can move up and down
but its front face always has the same X. We can solve the collision in two
parts. **When did the ball reach that X? What did the two Y intervals look
like at that instant?**

### 1. Locate the contact planes

`ball_x` always means the ball's **left** edge, even on the way right.

```text
Moving left                          Moving right

left paddle   ball                   ball            right paddle
[24, 30)      [30, 38)               [282, 290)      [290, 296)
     │        ←                              →       │
     └── contact at ball_x = 30      contact at ball_x = 282
```

- On the left the ball's left edge reaches the paddle's right edge at
  `24 + 6 = 30`.
- On the right the ball's **right** edge reaches the paddle's left edge at
  `320 - 24 - 6 = 290`. Solve `ball_x + 8 = 290` to get `ball_x = 282`.

As a symmetry check, both contact positions are 126 pixels from the
ball's starting X of 156.

### 2. Check whether we crossed a face

The function saves `start_x` and `vx` before advancing `game.ball_x`.
The new X is provisional. For a left hit to be possible, all three parts
of this expression must hold.

```cpp
vx < 0.0f && start_x >= left_contact_x && game.ball_x <= left_contact_x
```

The ball must be moving left, start on the court side of the face or
exactly on it, and finish at or beyond the face. The right side reverses
all three comparisons. This rules out a late save when the ball was
already behind a paddle. It also prevents a ball that just bounced from
flipping back again as it leaves.

If neither face was crossed, keep the proposed X and return. In particular,
a stationary ball cannot reach the division in the next step.

### 3. Solve for time

Take the row named `moving paddle reaches`. The ball starts at X = 40,
moves at −80 px/s and the step lasts 0.25 seconds. Its proposed X is
`40 + (-80 × 0.25) = 20`, so it crosses 30.

```text
time          0 s               ?                 0.25 s
ball X        40  ────────────→ 30 ─────────────→ 20
              start             face              proposed end
```

We already have the equation for X. This time the unknown is `t`.

```text
x(t)                 = start_x + vx × t
contact_x            = start_x + vx × contact_time
contact_x - start_x  =           vx × contact_time
contact_time         = (contact_x - start_x) / vx
                     = (30 - 40) / -80
                     = 0.125 seconds
```

Two negative numbers give a positive time. The numerator is a displacement
in pixels and the denominator is pixels per second, so the quotient is in
seconds **since the start of this step**. It's already a time. Multiplying
it by the frame duration again would be a units error. The crossing check
established that the answer lies between zero and the step duration.

You can verify it another way. The ball travels 20 pixels during the step
and the face is 10 pixels away. The fraction of the step is `10 / 20 = 0.5`.
Half of 0.25 seconds is the same 0.125 seconds.

### 4. Compare both objects at that time

The left paddle starts at Y = 102 and moves up at 200 px/s. At contact it
has moved only 25 pixels. Its top is 77. By the end of the step its top
will be 52. Now compare two real test cases with zero vertical ball speed.

| Time | Paddle interval | Ball at Y = 80 | Ball at Y = 65 |
| --- | --- | --- | --- |
| Start | [102, 138) | [80, 88) | [65, 73) |
| **Contact at 0.125 s** | **[77, 113)** | **Overlaps, hit** | **Ends at 73, miss** |
| End at 0.25 s | [52, 88) | Would overlap | Would also overlap |

In the second shot the paddle arrives too late. A check using its final
position would award both saves. This is why `update` calls
`move_ball_horizontally` while the Y coordinates still describe
the **start** of the frame.
`y_after` can then evaluate the ball and the human paddle at the same
`contact_time`, including their court limits.

For two vertical intervals to overlap, the ball's bottom has to extend
below the paddle's top **and** the ball's top has to be above the paddle's
bottom. Remember that larger Y means lower on screen.

```cpp
ball_y + ball_size > paddle_y && ball_y < paddle_y + paddle_height
```

The strict comparisons are a rule choice. Against a paddle starting at 102,
a ball at 94 ends at 102 and just touches a corner. That's a miss. Move it
down one pixel to 95 and the two shapes share row 102. That's a hit.

### 5. Respond and finish the step

A hit sets `game.ball_x = contact_x` and reverses `vx`. A miss keeps the
proposed X and original velocity. A vertical paddle changes horizontal
motion, so the ball still completes its vertical movement for the whole
step. The human paddle also finishes moving to 52 in both cases.

| Test | Final X | Final vx | Why |
| --- | --- | --- | --- |
| `moving paddle reaches` | 30 | +80 | Stop at the face and head right next frame |
| `moving paddle too late` | 20 | −80 | Continue left past the face |

**Try the reverse mistake.** In `diagonal hit` the paddle stays at
`[102, 138)`. The ball starts at Y = 90 with `vy = +200`. At contact its
top is `90 + 200 × 0.125 = 115`. At the end it is 140. Checking only the
end would lose a real hit. The game finishes at `(30, 140)` with velocity
`(+80, +200)`.

### What this model approximates

The game finds the crossing time along X, then discards leftover horizontal
travel on a hit. A perfectly reflected ball in the first example would
travel ten pixels back to X = 40 during the remaining 0.125 seconds.

Likewise, `y_after` clamps position at a wall. If the ball should hit a
wall *before* reaching a paddle in one long step, it doesn't simulate the
trip back from that wall during the same step. The model handles one
response per axis, including both axes at once in
`test_simultaneous_wall_and_paddle_hit`. That is why the one-step versus
four-step test uses unobstructed movement.

A useful next experiment is to subdivide a long frame into shorter steps.
A more exact solution finds the earliest impact, advances to it, reflects,
then processes the remaining time. In either case, keep the time units
explicit and add tests for the changed behavior.

## Score and reset

Missing a paddle and losing a point are two separate events. Once past the
front face, the ball should remain visible as it travels off screen. Wait
for the **trailing edge** to leave. Follow the end of `update` in
[game.cpp](src/game.cpp).

| Exit | Last X with one pixel visible | First X fully outside, moving in whole pixels | Point awarded |
| --- | --- | --- | --- |
| Left | −7 | −8, when `ball_x + ball_size <= 0` | `red_points`, orange computer on the right |
| Right | 319 | 320, when `ball_x >= screen_width` | `blue_points`, teal player on the left |

Follow the field used by each `draw_score` call to match the score names
to the paddle colors on screen.

**Order matters.** The `save before exit` test starts the ball at X = 40
with `vx = -200`. Its proposed position after 0.25 seconds is −10, fully
off screen. But it crosses the paddle at `(30 - 40) / -200 = 0.05` seconds
and hits it. Resolving that collision first leaves X = 30, so nobody scores.

On a real exit, increment one counter and call
[`reset_rally`](src/game.cpp#L90). Assigning a new `Game{}` here would
erase the point just won.

| Reset for the next rally | Carry forward |
| --- | --- |
| Ball at (156, 116), both velocity components zero, `computer_returns` zero | Scores including the new point, both paddles at their updated positions |

Resetting to center removes the off-screen condition, so the same miss
cannot score twice. `test_scoring_and_reset` alternates four misses, checks
the 2–2 score and waits 60 simulated frames before serving. In the console
loop `try_serve` runs **before** `update`. That's why a held button starts
another rally on the following frame.

## Draw the score

The simulation now knows who scored. We can already test that without
drawing a single digit. To show it on the N64, open
[`draw_digit`](src/main.cpp#L40) and [`draw_score`](src/main.cpp#L61).

### Make a tiny bitmap font

A **bitmap font** describes which cells to fill for each character. Here a
digit is three cells wide and five tall. A `#` turns a cell on. A dot leaves
the background visible. This is the pattern for 2.

```text
###
..#
###
#..
###
```

The `font` array stores all ten digits side by side, with one space between
neighbors. Each row holds `10 × 3 + 9 = 39` visible characters and the
terminating zero byte of a C++ string literal. The **stride**, or distance
from one digit's start to the next, is four characters. Digit 2 therefore
starts at column `2 × 4 = 8`, counting from zero.

`draw_digit` visits five rows and three columns starting at that offset.
For each `#` it draws a 2 × 2 box at `(x + col × 2, y + row × 2)`.
The resulting digit is 6 × 10 pixels. That same `box` function now draws
the net, the paddles, the ball and every lit cell of the score.

### Center a changing number of digits

Scores are centered at X = 80 and X = 240, halfway across each half of
the screen. There are 14 rows above the top wall. A ten-pixel digit fits
with `(14 - 10) / 2 = 2` rows of margin above and below.

Take **12** on the left. Each extra digit adds eight pixels to the
width, including the two-pixel gap. Working from the units digit makes
it easy to extract digits with integer arithmetic.

1. A single digit would start at `80 - 6 / 2 = 77`. The first loop counts
   one extra digit, shifting the units digit four pixels right to X = 81.
2. `12 % 10` gives 2. Draw it at `(81, 2)`. Subtract eight from X.
   Integer division `12 / 10` leaves 1.
3. Draw 1 at `(73, 2)`. The next division leaves zero. The full number
   spans `[73, 87)`, centered at 80.

The `do ... while` loop draws once even when the score begins at zero.
`points` is passed by value, so repeatedly dividing it never changes the
score in `Game`. The caller selects each paddle's color before drawing
that paddle and its digits.

**Visual check.** Temporarily set `game.blue_points = 12;` and
`game.red_points = 7;` just after `pong::Game game;` in `main`. Rebuild
and reload. The 7 should start at X = 237. Remove those assignments when
you're done. A rendering change here leaves the host tests unchanged.

## Give the computer a turn

A stationary right paddle makes a good collision target, but a poor opponent.
A computer that teleports to the ball every frame would have the opposite
problem. Give it a decision rule and a limit on how far it can move.

### Choose a target

At the start of `update`, [`plan_computer_move`](src/game.cpp#L34) looks at
the current state and returns a `ComputerMove` containing a starting Y, a
target Y and a speed. The computer reacts to what it sees now. It makes no
prediction about future wall bounces.

| Ball at the start of the step | Target for the paddle's top |
| --- | --- |
| Between the faces, moving right | Align the paddle's center with the ball's current center |
| Between the faces, moving left | Return to `paddle_start_y`, which is 102 |
| Waiting for a serve or already past a face | Hold the current Y |

The two objects have different heights. Setting their tops equal would put
the paddle's center 14 pixels below the ball's center. Solve for the top
that aligns them instead.

```text
target_y + 36 / 2 = ball_y + 8 / 2
target_y          = ball_y + 4 - 18
                  = ball_y - 14
```

Clamp that target to `[16, 188]`. If the ball is at Y = 16, perfect
alignment would put the paddle at 2, outside the court. The nearest legal
target is 16.

### Limit travel and stop at the target

`ComputerMove::y_at` answers “Where will the paddle be after this much
time?” The trailing `const` promises that asking the question leaves the
plan unchanged.

```cpp
float y_at(float seconds) const {
    const float max_step = speed * seconds;
    return std::clamp(target_y, start_y - max_step, start_y + max_step);
}
```

The first clamp chose a legal target. This one picks the closest position
the paddle can **reach in time**. If the target is two pixels away and the
paddle could move five, it moves only two. That keeps it from overshooting
and jittering back and forth.

Return to `test_paddle_collisions`. In `computer reaches` the ball starts
at `(272, 80)` with velocity `(+80, 0)`. The right face is reached at
`(282 - 272) / 80 = 0.125` seconds. The computer starts at 102 and wants
to reach `80 - 14 = 66`.

| Time | Maximum travel at 150 px/s | Reachable interval | Actual top |
| --- | --- | --- | --- |
| Contact at 0.125 s | 18.75 | [83.25, 120.75] | 83.25 |
| End at 0.25 s | 37.5 | [64.5, 139.5] | 66 |

The ball spans `[80, 88)` at contact. Its bottom extends 4.75 pixels past
the paddle's top, enough for a return. In `computer too late` the ball is
ten pixels higher. Its bottom is only 78. The paddle still can't get above
83.25 in time, so the shot passes.

Both queries use **the same plan**. Evaluating `computer.y_at(contact_time)`
doesn't move the paddle. `computer.y_at(seconds)` later supplies the final
position. If the collision code moved it first and then advanced it for
another full frame, the computer would get extra time.

### Make a long rally winnable

Paddle hits preserve the magnitudes of both velocity components. At some
angles a fast opponent could follow the same pattern for a long time.
Each successful computer return makes the next one harder.

```text
speed = max(60, 150 - 10 × computer_returns) px/s
```

The computer starts at 150, plays at 140 after the first return and reaches
its floor of 60 after nine. Only a right-paddle hit increments the count.
Because the plan was created before collision detection, a hit changes
speed on the **next** frame. A point clears the count.

**Trace the timing.** In [`test_computer_slowdown`](tests/game_test.cpp#L80)
the ball is at Y = 78, so the target is 64. The paddle reaches 64.5 at
the end of the first
quarter second at 150 px/s. Now the ball is heading away. At 140 px/s
the next quarter second brings the paddle 35 pixels back toward center,
to 99.5. The test would catch a slowdown applied one frame too early.

## Debug a rally

You can now read `update` as a sequence of decisions about time.

1. Return for a zero-length step. Otherwise choose the player's velocity
   and make one computer plan from the starting positions.
2. Advance X and resolve a possible paddle hit using the original Y values.
3. Advance both paddles and the ball vertically for the full step.
4. Reverse vertical velocity if the ball has moved into a wall.
5. Check the trailing edge for a point and reset the rally if needed.

Back in `main` the renderer sees the result. This ordering is part of the
game's behavior. Moving one line can change which instant a collision
observes or who gets a point.

### Reproduce a shot without the emulator

Here's a small experiment you can run from the project root. It compiles
the current game rules with a temporary entry point supplied on standard
input. The only output file is `build/one_shot`.

```sh
mkdir -p build
c++ -std=c++17 -Isrc src/game.cpp -x c++ - -o build/one_shot <<'CPP'
#include "game.hpp"
#include <cstdio>

int main() {
    pong::Game game;
    game.ball_x = 40.0f;
    game.ball_y = 80.0f;
    game.ball_horizontal_velocity = -80.0f;

    pong::update(game, pong::Direction::UP, 0.25f);

    std::printf("paddle=%.0f ball=(%.0f, %.0f) vx=%.0f\n",
                game.left_y, game.ball_x, game.ball_y,
                game.ball_horizontal_velocity);
}
CPP
./build/one_shot
```

Expect `paddle=52 ball=(30, 80) vx=80`. Change just `80.0f` in the
`game.ball_y` assignment to `65.0f` and run the block again. Expect
`paddle=52 ball=(20, 65) vx=-80`. The difference between a return and
a miss is now reproducible with one input value.

To see why, debug **game_test** in CLion. In `test_paddle_collisions` stop
on the call to `pong::update` inside the loop. Use a breakpoint condition
of `test.start_x == 40 && test.start_y == 80`. Step into `update` and
then `move_ball_horizontally`. Stop at the overlap check and inspect
`start_x`, `game.ball_x`, `contact_time`, `ball_y` and `paddle_y`.
You should see 40, 20, 0.125, 80 and 77. Step past the hit and watch
`game.ball_x` change a second time, from 20 to 30.

### Turn an observation into a test

The [test program](tests/game_test.cpp) uses ordinary C++ functions and
a `main` that calls them. There are three ways a check can fail.

- `static_assert` checks the direction values and input combinations
  during compilation. `direction_from_input` is `constexpr`, so calls with
  constant arguments can be evaluated then.
- `assert` checks a condition at runtime and stops at the first failure.
  Defining `NDEBUG` disables these checks, so the CMake test target passes
  `-UNDEBUG` to keep them enabled.
- `expect_ball_at` accepts a difference of up to 0.001 pixels per axis.
  Many decimal fractions have no exact binary floating-point representation.
  This helper reports the case name, expected and actual positions and
  increments `failures` so other cases can still run. The test program
  returns a failing exit status if any such checks failed.

For a new rule, **arrange** one starting state, **act** by calling `update`
once and **assert** the observable result. For several similar cases, add
rows to a table like the one in `test_wall_bounces`. Pick values on both
sides of a boundary and one exactly on it. Include a case moving away to
catch a second, unwanted bounce. Keep a copy of the initial state when
comparing before and after.

Run `make test` after each change. The host suite checks the rules and how
two booleans map to a `Direction`. Use `make` and ares to check the parts
in `main.cpp`, including controller polling, the analog dead zone, frame
timing and the rendered score. Play a few rallies to judge the difficulty.

### Three experiments to try next

1. **Find the last possible save.** Keep the experiment's velocity and
   paddle movement. Try Y = 69 and then 70. At contact, the paddle's top
   is 77. Predict which shot shares exactly one pixel with it, then
   add the pair to `test_paddle_collisions`.
2. **Preserve the bounce distance.** Change the overshooting wall case
   to expect 22 instead of 16 at the top. Make the corresponding bottom
   case symmetric. Determine how much time remained after impact before
   changing the implementation. Decide what should happen on a very long
   frame that could reach a second wall.
3. **Tune the opponent.** Try setting `slowdown_per_return` to zero.
   Predict which assertion in `test_computer_slowdown` will fail first.
   Play a few rallies. Restore the original setting, then vary only
   `computer_start_speed`. Compare the opening shot with a long rally.

For each experiment, write down the expected next state before running
the code. If the picture surprises you, reduce it to a starting position,
a velocity, an input and a duration. That gives you a single frame you can
inspect as often as you need.
