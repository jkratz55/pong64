/// @file
/// @brief N64 controller polling, rendering, and frame timing.

#include "game.hpp"

#include <rdk.h>

namespace {

constexpr int wall_thickness = 2;

/// Combines the controller's D-pad and analog stick input.
///
/// @return The left paddle direction. Stick values from -20 through 20
///         are neutral, and opposing inputs cancel each other.
pong::Direction read_direction(const joypad_inputs_t& pad) {
    constexpr int dead_zone = 20;
    const bool up = pad.btn.d_up || pad.stick_y > dead_zone;
    const bool down = pad.btn.d_down || pad.stick_y < -dead_zone;
    return pong::direction_from_input(up, down);
}

/// Fills a rectangle using the current RDP fill color.
///
/// @param x Left edge in screen pixels.
/// @param y Top edge in screen pixels.
/// @param width Horizontal extent in pixels.
/// @param height Vertical extent in pixels.
void box(int x, int y, int width, int height) {
    // RDPQ uses top-left and exclusive bottom-right coordinates.
    rdpq_fill_rectangle(x, y, x + width, y + height);
}

constexpr int digit_scale = 2;
constexpr int digit_width = 3;
constexpr int digit_height = 5;
constexpr int digit_stride = digit_width + 1; // One empty column between digits.

/// Draws one decimal digit using the same filled rectangles as the court.
void draw_digit(int digit, int x, int y) {
    static constexpr char font[digit_height][10 * digit_stride] = {
        // 0   1   2   3   4   5   6   7   8   9
        "### .#. ### ### #.# ### ### ### ### ###",
        "#.# ##. ..# ..# #.# #.. #.. ..# #.# #.#",
        "#.# .#. ### ### ### ### ### .#. ### ###",
        "#.# .#. #.. ..# ..# ..# #.# .#. #.# ..#",
        "### ### ### ### ..# ### ### .#. ### ###",
    };

    const int first_col = digit * digit_stride;
    for (int row = 0; row < digit_height; ++row) {
        for (int col = 0; col < digit_width; ++col) {
            if (font[row][first_col + col] == '#') {
                box(x + col * digit_scale, y + row * digit_scale, digit_scale, digit_scale);
            }
        }
    }
}

/// Centers a non-negative score above one half of the court in the current fill color.
void draw_score(int points, int center_x) {
    constexpr int y = (pong::court_top - wall_thickness - digit_height * digit_scale) / 2;
    constexpr int advance = digit_stride * digit_scale;

    // Start with the units digit. Each extra digit shifts it half a stride right.
    int x = center_x - digit_width * digit_scale / 2;
    for (int remaining = points; remaining >= 10; remaining /= 10) {
        x += advance / 2;
    }

    // Draw right to left, including one digit when the score is zero.
    do {
        draw_digit(points % 10, x, y);
        x -= advance;
        points /= 10;
    } while (points > 0);
}

/// Clears the attached framebuffer and draws the court, scores, paddles, and ball.
///
/// @param game Current positions, truncated to whole pixels when drawn.
/// @pre The caller has attached a framebuffer with rdpq_attach().
void draw(const pong::Game& game) {
    using namespace pong;

    // Clear the frame
    rdpq_clear(RGBA32(8, 16, 40, 255));
    rdpq_set_mode_fill(RGBA32(48, 72, 104, 255));

    // Draw the court
    box(16, court_top - wall_thickness, screen_width - 32, wall_thickness);
    box(16, court_bottom, screen_width - 32, wall_thickness);
    for (int y = court_top + 4; y < court_bottom; y += 16) {
        box(screen_width / 2 - 1, y, 2, 8);
    }

    // Draw each paddle and its score in the same color.
    rdpq_set_fill_color(RGBA32(64, 240, 208, 255));
    box(paddle_inset, game.left_y, paddle_width, paddle_height);
    draw_score(game.blue_points, screen_width / 4);

    rdpq_set_fill_color(RGBA32(255, 120, 72, 255));
    box(screen_width - paddle_inset - paddle_width, game.right_y, paddle_width, paddle_height);
    draw_score(game.red_points, 3 * screen_width / 4);

    // Draw the ball
    rdpq_set_fill_color(RGBA32(255, 248, 208, 255));
    box(game.ball_x, game.ball_y, ball_size, ball_size);
}

} // namespace

/// Initializes the N64 display, graphics queue, and controllers, then runs
/// one game update per frame until the console is reset or powered off.
int main() {
    display_init(RESOLUTION_320x240, DEPTH_16_BPP, 2, GAMMA_NONE, FILTERS_RESAMPLE);
    rdpq_init();
    joypad_init();

    pong::Game game;
    auto previous = get_ticks();
    while (true) {
        // Wait for a free framebuffer before measuring the time since the last frame.
        auto* frame = display_get();
        const auto now = get_ticks();
        const float seconds = static_cast<float>(now - previous) / TICKS_PER_SECOND;
        previous = now;

        joypad_poll();
        const auto pad = joypad_get_inputs(JOYPAD_PORT_1);
        const auto direction = read_direction(pad);

        // Player timing varies the seed even when emulator boot timing is identical.
        pong::try_serve(game, direction, pad.btn.a, static_cast<std::uint32_t>(now));
        pong::update(game, direction, seconds);

        // Render the state to screen
        rdpq_attach(frame, nullptr);
        draw(game);
        rdpq_detach_show();
    }
}
