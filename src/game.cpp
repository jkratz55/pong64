#include "game.hpp"

#include <algorithm>
#include <cmath>
#include <random>

namespace pong {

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
    constexpr float paddle_speed = 150.0f; // pixels per second

    game.left_y += static_cast<int>(direction) * paddle_speed * seconds;

    // The paddle's bottom edge must stay inside the court too.
    game.left_y = std::clamp<float>(game.left_y, court_top, court_bottom - paddle_height);

    // Move the ball using its velocity at the start of the frame.
    game.ball_x += game.ball_horizontal_velocity * seconds;
    game.ball_y += game.ball_vertical_velocity * seconds;

    // ball_y is the top of the ball. Only bounce when moving into a wall.
    constexpr int max_ball_y = court_bottom - ball_size;
    const bool hit_top = game.ball_y <= court_top && game.ball_vertical_velocity < 0.0f;
    const bool hit_bottom = game.ball_y >= max_ball_y && game.ball_vertical_velocity > 0.0f;

    // Stop at the wall this frame. Move away from it on the next frame.
    game.ball_y = std::clamp<float>(game.ball_y, court_top, max_ball_y);
    if (hit_top || hit_bottom) {
        game.ball_vertical_velocity = -game.ball_vertical_velocity;
    }

    // TODO: Bounce off the paddles.
    // TODO: Award a point on a miss and reset the ball.
}

} // namespace pong
