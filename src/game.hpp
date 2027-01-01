#pragma once

namespace pong {

// Coordinates are in pixels, measured from the top left of the screen.
constexpr int screen_width = 320;
constexpr int screen_height = 240;
constexpr int court_top = 16;
constexpr int court_bottom = screen_height - 16;
constexpr int paddle_width = 6;
constexpr int paddle_height = 36;
constexpr int paddle_inset = 24;
constexpr int ball_size = 8;

// Screen Y increases downward, so these values give the sign of the movement.
enum class Direction {
    UP = -1,
    NONE = 0,
    DOWN = 1
};

constexpr Direction direction_from_input(bool up, bool down) {
    if (up == down) {
        return Direction::NONE; // Neither direction or both at once.
    }
    return up ? Direction::UP : Direction::DOWN;
}

// Store the top-left corner of each object, including fractional pixels.
struct Game {
    float left_y = (screen_height - paddle_height) / 2.0f;
    float right_y = (screen_height - paddle_height) / 2.0f;
    float ball_x = (screen_width - ball_size) / 2.0f;
    float ball_y = (screen_height - ball_size) / 2.0f;
};

void update(Game& game, Direction direction, float seconds);

} // namespace pong
