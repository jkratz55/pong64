/// @file
/// @brief Court geometry, input mapping, and game state shared by the N64 and host tests.

#pragma once

#include <cstdint>

/// Game coordinates are in pixels from the top-left corner of the screen.
/// X increases to the right and Y increases downward.
namespace pong {

constexpr int screen_width = 320;                ///< Framebuffer width in pixels.
constexpr int screen_height = 240;               ///< Framebuffer height in pixels.
constexpr int court_top = 16;                    ///< First playable pixel row.
constexpr int court_bottom = screen_height - 16; ///< First row below the playable area.
constexpr int paddle_width = 6;                  ///< Paddle width in pixels.
constexpr int paddle_height = 36;                ///< Paddle height in pixels.
constexpr int paddle_inset = 24;                 ///< Horizontal gap to the screen edge in pixels.
constexpr int ball_size = 8;                     ///< Side length of the square ball in pixels.

constexpr float paddle_start_y = (court_top + court_bottom - paddle_height) / 2.0f; ///< Centered paddle top.
constexpr float ball_start_x = (screen_width - ball_size) / 2.0f;  ///< Left edge at center court.
constexpr float ball_start_y = (screen_height - ball_size) / 2.0f; ///< Top edge at center court.

/// Vertical input whose numeric value gives the sign of the requested Y movement.
enum class Direction {
    UP = -1,  ///< Move toward the top of the court.
    NONE = 0, ///< Hold position.
    DOWN = 1  ///< Move toward the bottom of the court.
};

/// Combines vertical input from all controls for one player.
///
/// @param up Whether any control requests upward movement.
/// @param down Whether any control requests downward movement.
/// @return The requested direction, or Direction::NONE if both or neither are active.
constexpr Direction direction_from_input(bool up, bool down) {
    if (up == down) {
        return Direction::NONE;
    }
    return up ? Direction::UP : Direction::DOWN;
}

/// Paddle positions, ball motion, rally state, and scores for the current game.
///
/// Positions refer to each object's top-left corner. Fractional pixels carry
/// over between frames so small movements accumulate.
struct Game {
    float left_y = paddle_start_y;                          ///< Top of the human paddle.
    float right_y = paddle_start_y;                         ///< Top of the computer paddle.
    float ball_x = ball_start_x;                            ///< Left edge of the ball.
    float ball_y = ball_start_y;                            ///< Top edge of the ball.
    float ball_horizontal_velocity = 0.0f;                  ///< Pixels per second, positive to the right.
    float ball_vertical_velocity = 0.0f;                    ///< Pixels per second, positive downward.
    int computer_returns = 0;                               ///< Computer hits in the current rally.
    int red_points = 0;                                     ///< Right player's score.
    int blue_points = 0;                                    ///< Left player's score.
};

/// Launches a stationary ball on the first paddle movement or serve button press.
/// The seed selects a direction while the total speed stays constant.
/// Subsequent input has no effect on a ball already in motion.
void try_serve(Game& game, Direction direction, bool serve_pressed, std::uint32_t seed);

/// Moves both paddles and the ball for one time step.
/// The computer tracks an incoming ball and moves back toward the middle
/// when the ball travels away. It slows with each return and holds position
/// between rallies. A new rally starts at full speed.
///
/// Top and bottom walls reverse the ball's vertical velocity. A paddle reverses
/// its horizontal velocity if the ball overlaps it when crossing its front face.
/// The ball stops at the contact point on the bouncing axis for this step.
/// Once the entire ball leaves the screen, the opposite player earns one point
/// and the ball returns to center, stationary and ready for the next serve.
///
/// @param[in,out] game State to update.
/// @param direction Left paddle direction applied for this time step.
/// @param seconds Non-negative elapsed time in seconds.
/// @post Both paddle tops lie between court_top and `court_bottom - paddle_height`, inclusive.
/// @post The ball's top lies between court_top and `court_bottom - ball_size`, inclusive.
void update(Game& game, Direction direction, float seconds);

} // namespace pong
