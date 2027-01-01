#include "game.hpp"

#include <algorithm>
#include <cmath>
#include <random>

namespace pong {

namespace {

// Paddle speeds in pixels per second.
constexpr float paddle_speed = 200.0f;
constexpr float computer_start_speed = 150.0f;
constexpr float computer_min_speed = 60.0f;
constexpr float slowdown_per_return = 10.0f;

// Ball X at contact. The ball's right edge hits the right paddle first.
constexpr int left_contact_x = paddle_inset + paddle_width;
constexpr int right_contact_x = screen_width - paddle_inset - paddle_width - ball_size;

// Keep this frame's decision fixed. A hit changes the speed starting next frame.
struct ComputerMove {
    float start_y;
    float target_y;
    float speed;

    // Stop at the target if we can reach it in the available time.
    float y_at(float seconds) const {
        const float max_step = speed * seconds;
        return std::clamp(target_y, start_y - max_step, start_y + max_step);
    }
};

ComputerMove plan_computer_move(const Game& game) {
    // Hold position before a serve or once the ball has passed a paddle.
    float target_y = game.right_y;
    const bool between_paddles = game.ball_x >= left_contact_x && game.ball_x <= right_contact_x;
    if (between_paddles && game.ball_horizontal_velocity > 0.0f) {
        // Aim the paddle's center at the ball's current center.
        const float ball_center = game.ball_y + ball_size / 2.0f;
        target_y = std::clamp<float>(ball_center - paddle_height / 2.0f,
                                     court_top, court_bottom - paddle_height);
    } else if (between_paddles && game.ball_horizontal_velocity < 0.0f) {
        target_y = paddle_start_y;
    }

    // Repeated returns get harder, even if the ball keeps the same angle.
    const float slowdown = game.computer_returns * slowdown_per_return;
    const float speed = std::max(computer_min_speed, computer_start_speed - slowdown);
    return {game.right_y, target_y, speed};
}

// Use the same court limits at the instant of contact and at the end of the frame.
float y_after(float y, float velocity, float seconds, int height) {
    return std::clamp<float>(y + velocity * seconds, court_top, court_bottom - height);
}

void move_ball_horizontally(Game& game, float left_velocity, const ComputerMove& computer, float seconds) {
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
        : computer.y_at(contact_time);

    // Touching just the corner is a miss.
    if (ball_y + ball_size > paddle_y && ball_y < paddle_y + paddle_height) {
        game.ball_x = contact_x;
        game.ball_horizontal_velocity = -vx;
        if (crossed_right) {
            ++game.computer_returns;
        }
    }
}

void reset_rally(Game& game) {
    game.ball_x = ball_start_x;
    game.ball_y = ball_start_y;
    game.ball_horizontal_velocity = 0.0f;
    game.ball_vertical_velocity = 0.0f;
    game.computer_returns = 0;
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

    const float left_velocity = static_cast<int>(direction) * paddle_speed;
    const ComputerMove computer = plan_computer_move(game);

    // Use the same plan at the instant of contact and at the end of the frame.
    move_ball_horizontally(game, left_velocity, computer, seconds);
    game.left_y = y_after(game.left_y, left_velocity, seconds, paddle_height);
    game.right_y = computer.y_at(seconds);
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
        reset_rally(game);
    } else if (game.ball_x >= screen_width) {
        ++game.blue_points;
        reset_rally(game);
    }
}

} // namespace pong
