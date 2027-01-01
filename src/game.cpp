#include "game.hpp"

#include <algorithm>
#include <cmath>
#include <random>

namespace pong {

namespace {

// Use the same court limits at the instant of contact and at the end of the frame.
float y_after(float y, float velocity, float seconds, int height) {
    return std::clamp<float>(y + velocity * seconds, court_top, court_bottom - height);
}

void move_ball_horizontally(Game& game, float left_velocity, float seconds) {
    // X is the ball's left edge. Its right edge hits the right paddle first.
    constexpr int left_contact_x = paddle_inset + paddle_width;
    constexpr int right_contact_x = screen_width - paddle_inset - paddle_width - ball_size;

    const float start_x = game.ball_x;
    const float vx = game.ball_horizontal_velocity;
    game.ball_x += vx * seconds;

    // A paddle can't catch a ball that has already passed its front face.
    const bool crossed_left =
        vx < 0.0f && start_x >= left_contact_x && game.ball_x <= left_contact_x;
    const bool crossed_right =
        vx > 0.0f && start_x <= right_contact_x && game.ball_x >= right_contact_x;
    if (!crossed_left && !crossed_right) {
        return;
    }

    // Check both objects at the same instant, even if they move past each other this frame.
    const float contact_x = crossed_left ? left_contact_x : right_contact_x;
    const float contact_time = (contact_x - start_x) / vx;
    const float ball_y = y_after(game.ball_y, game.ball_vertical_velocity, contact_time, ball_size);
    const float paddle_y = crossed_left
        ? y_after(game.left_y, left_velocity, contact_time, paddle_height)
        : game.right_y;

    // Touching just the corner is a miss.
    if (ball_y + ball_size > paddle_y && ball_y < paddle_y + paddle_height) {
        game.ball_x = contact_x;
        game.ball_horizontal_velocity = -vx;
    }
}

void reset_ball(Game& game) {
    game.ball_x = ball_start_x;
    game.ball_y = ball_start_y;
    game.ball_horizontal_velocity = 0.0f;
    game.ball_vertical_velocity = 0.0f;
}

} // namespace

void try_serve(Game& game, Direction direction, bool serve_pressed, std::uint32_t seed) {
    if (direction == Direction::NONE && !serve_pressed) {
        return;
    }
    if (game.ball_horizontal_velocity != 0.0f || game.ball_vertical_velocity != 0.0f) {
        return;
    }

    // Keep both components between 80 and 200 px/s so every serve is diagonal.
    constexpr float min_component = 80.0f;
    constexpr float max_component = 200.0f;
    constexpr float speed_squared = min_component * min_component + max_component * max_component;

    std::minstd_rand random(seed);
    std::uniform_real_distribution<float> horizontal_speed(min_component, max_component);
    std::bernoulli_distribution coin_flip;

    // Pythagoras gives us the vertical speed for the chosen horizontal speed.
    const float vx = horizontal_speed(random);
    const float vy = std::sqrt(speed_squared - vx * vx);
    game.ball_horizontal_velocity = coin_flip(random) ? vx : -vx;
    game.ball_vertical_velocity = coin_flip(random) ? vy : -vy;
}

void update(Game& game, Direction direction, float seconds) {
    if (seconds == 0.0f) {
        return;
    }

    constexpr float paddle_speed = 200.0f; // pixels per second
    const float left_velocity = static_cast<int>(direction) * paddle_speed;

    // Resolve paddle hits while both Y positions still describe the start of the frame.
    move_ball_horizontally(game, left_velocity, seconds);
    game.left_y = y_after(game.left_y, left_velocity, seconds, paddle_height);
    game.ball_y = y_after(game.ball_y, game.ball_vertical_velocity, seconds, ball_size);

    // ball_y is the top of the ball. Only bounce when moving into a wall.
    constexpr int max_ball_y = court_bottom - ball_size;
    const bool hit_top = game.ball_y <= court_top && game.ball_vertical_velocity < 0.0f;
    const bool hit_bottom = game.ball_y >= max_ball_y && game.ball_vertical_velocity > 0.0f;

    if (hit_top || hit_bottom) {
        game.ball_vertical_velocity = -game.ball_vertical_velocity;
    }

    // Score only when the ball's trailing edge has left the screen.
    if (game.ball_x + ball_size <= 0.0f) {
        ++game.red_points;
        reset_ball(game);
    } else if (game.ball_x >= screen_width) {
        ++game.blue_points;
        reset_ball(game);
    }
}

} // namespace pong
