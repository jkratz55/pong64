#include "game.hpp"

#include <algorithm>

namespace pong {

void update(Game& game, Direction direction, float seconds) {
    constexpr float paddle_speed = 150.0f; // pixels per second
    game.left_y += static_cast<int>(direction) * paddle_speed * seconds;

    // The paddle's bottom edge must stay inside the court too.
    game.left_y = std::clamp<float>(game.left_y, court_top, court_bottom - paddle_height);

    // TODO 1: Give the ball a velocity and move it using seconds.
    // TODO 2: Bounce off the top and bottom, then the paddles.
    // TODO 3: Award a point on a miss and reset the ball.
}

} // namespace pong
