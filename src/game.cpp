#include "game.hpp"

#include <algorithm>

namespace pong {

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
