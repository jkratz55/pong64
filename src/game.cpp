#include "game.hpp"

#include <algorithm>

namespace pong {

void update(Game& game, Input input, float seconds) {
    constexpr float paddle_speed = 150.0f; // pixels per second
    const float distance = paddle_speed * seconds;
    if (input.up) {
        game.left_y -= distance;
    }
    if (input.down) {
        game.left_y += distance;
    }

    // The paddle's bottom edge must stay inside the court too.
    game.left_y = std::clamp<float>(game.left_y, court_top, court_bottom - paddle_height);

    // TODO 1: Give the ball a velocity and move it using seconds.
    // TODO 2: Bounce off the top and bottom, then the paddles.
    // TODO 3: Award a point on a miss and reset the ball.
}

} // namespace pong
