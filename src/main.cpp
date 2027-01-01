#include "game.hpp"

#include <rdk.h>

namespace {

pong::Direction read_input() {
    joypad_poll();
    const auto pad = joypad_get_inputs(JOYPAD_PORT_1);
    constexpr int dead_zone = 20;
    const bool up = pad.btn.d_up || pad.stick_y > dead_zone;
    const bool down = pad.btn.d_down || pad.stick_y < -dead_zone;
    return pong::direction_from_input(up, down);
}

// The N64's drawing command takes two corners instead of a width and height.
void box(int x, int y, int width, int height) {
    rdpq_fill_rectangle(x, y, x + width, y + height);
}

void draw(const pong::Game& game) {
    using namespace pong;

    rdpq_clear(RGBA32(8, 16, 40, 255));
    rdpq_set_mode_fill(RGBA32(48, 72, 104, 255));
    box(16, court_top - 2, screen_width - 32, 2);
    box(16, court_bottom, screen_width - 32, 2);
    for (int y = court_top + 4; y < court_bottom; y += 16) {
        box(screen_width / 2 - 1, y, 2, 8);
    }

    rdpq_set_fill_color(RGBA32(64, 240, 208, 255));
    box(paddle_inset, game.left_y, paddle_width, paddle_height);
    rdpq_set_fill_color(RGBA32(255, 120, 72, 255));
    box(screen_width - paddle_inset - paddle_width, game.right_y, paddle_width, paddle_height);
    rdpq_set_fill_color(RGBA32(255, 248, 208, 255));
    box(game.ball_x, game.ball_y, ball_size, ball_size);
}

} // namespace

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

        pong::update(game, read_input(), seconds);

        rdpq_attach(frame, nullptr);
        draw(game);
        rdpq_detach_show();
    }
}
