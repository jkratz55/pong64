#include "game.hpp"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

namespace {

using pong::Direction;
using pong::Game;

static_assert(static_cast<int>(Direction::UP) == -1);
static_assert(static_cast<int>(Direction::NONE) == 0);
static_assert(static_cast<int>(Direction::DOWN) == 1);

static_assert(pong::direction_from_input(false, false) == Direction::NONE);
static_assert(pong::direction_from_input(true, false) == Direction::UP);
static_assert(pong::direction_from_input(false, true) == Direction::DOWN);
static_assert(pong::direction_from_input(true, true) == Direction::NONE);

void test_paddle_movement() {
    Game game;
    const float start = game.left_y;

    pong::update(game, Direction::NONE, 0.25f);
    assert(game.left_y == start);

    // At 200 pixels per second, a quarter second moves the paddle 50 pixels.
    pong::update(game, Direction::UP, 0.25f);
    assert(game.left_y == start - 50.0f);
    pong::update(game, Direction::DOWN, 0.25f);
    assert(game.left_y == start);

    pong::update(game, Direction::UP, 2.0f);
    assert(game.left_y == pong::court_top);
    pong::update(game, Direction::DOWN, 2.0f);
    assert(game.left_y + pong::paddle_height == pong::court_bottom);
}

Game game_with_ball_velocity(float vx, float vy) {
    Game game;
    game.ball_horizontal_velocity = vx;
    game.ball_vertical_velocity = vy;
    return game;
}

void test_computer_paddle() {
    Game game = game_with_ball_velocity(80.0f, 0.0f);
    const float center = game.right_y;
    game.ball_y = pong::court_top;

    // The computer can travel at most 37.5 pixels in a quarter second.
    pong::update(game, Direction::NONE, 0.25f);
    assert(game.right_y == center - 37.5f);
    pong::update(game, Direction::NONE, 0.5f);
    assert(game.right_y == pong::court_top);

    // As the ball heads away, return to center at the same speed and stop there.
    game.ball_horizontal_velocity = -80.0f;
    pong::update(game, Direction::NONE, 0.25f);
    assert(game.right_y == pong::court_top + 37.5f);
    pong::update(game, Direction::NONE, 0.5f);
    assert(game.right_y == center);

    // Aim at the ball's center at the start of the step, without overshooting.
    game.ball_horizontal_velocity = 80.0f;
    game.ball_vertical_velocity = 40.0f;
    game.ball_y = 124.0f;
    pong::update(game, Direction::NONE, 0.25f);
    assert(game.right_y + pong::paddle_height / 2.0f == 128.0f);

    game.ball_y = pong::court_bottom - pong::ball_size;
    game.ball_vertical_velocity = 0.0f;
    pong::update(game, Direction::NONE, 1.0f);
    assert(game.right_y + pong::paddle_height == pong::court_bottom);
}

void test_computer_slowdown() {
    Game game = game_with_ball_velocity(80.0f, 0.0f);
    game.ball_x = 272.0f;
    game.ball_y = 78.0f;

    // A return halfway through this frame still uses 150 px/s for the whole frame.
    pong::update(game, Direction::NONE, 0.25f);
    assert(game.computer_returns == 1);
    assert(game.right_y == 64.5f);

    // On the next frame the computer recovers toward center at 140 px/s.
    pong::update(game, Direction::NONE, 0.25f);
    assert(game.right_y == 64.5f + 35.0f);

    // Even a very long rally leaves the computer able to move at 60 px/s.
    game.computer_returns = 20;
    game.right_y = pong::court_top;
    pong::update(game, Direction::NONE, 0.25f);
    assert(game.right_y == pong::court_top + 15.0f);
}

// Report all ball movement failures in one run.
int failures = 0;

void expect_ball_at(const char* name, const Game& game, float expected_x, float expected_y) {
    constexpr float tolerance = 0.001f; // Pixels of floating-point rounding error.
    if (std::fabs(game.ball_x - expected_x) <= tolerance &&
        std::fabs(game.ball_y - expected_y) <= tolerance) {
        return;
    }

    std::fprintf(stderr, "FAIL %s: expected (%.4f, %.4f), got (%.4f, %.4f)\n",
                 name, expected_x, expected_y, game.ball_x, game.ball_y);
    ++failures;
}

void test_serve_controls() {
    Game game;
    game.right_y = 60.0f;
    const Game start = game;
    pong::try_serve(game, Direction::NONE, false, 123);
    pong::update(game, Direction::NONE, 1.0f);
    expect_ball_at("waiting for input", game, start.ball_x, start.ball_y);
    assert(game.right_y == start.right_y);

    // A and either paddle direction should give the same serve for the same seed.
    pong::try_serve(game, Direction::NONE, true, 456);
    assert(game.ball_horizontal_velocity != 0.0f);
    assert(game.ball_vertical_velocity != 0.0f);
    const Game launched = game;
    for (Direction input : {Direction::UP, Direction::DOWN}) {
        Game paddle_serve;
        pong::try_serve(paddle_serve, input, false, 456);
        assert(paddle_serve.ball_horizontal_velocity == launched.ball_horizontal_velocity);
        assert(paddle_serve.ball_vertical_velocity == launched.ball_vertical_velocity);
    }

    // Holding the controls across frames must not change the current serve.
    pong::update(game, Direction::NONE, 0.25f);
    pong::try_serve(game, Direction::DOWN, true, 789);
    assert(game.ball_horizontal_velocity == launched.ball_horizontal_velocity);
    assert(game.ball_vertical_velocity == launched.ball_vertical_velocity);
}

void test_serve_velocities() {
    constexpr float expected_speed_squared = 80.0f * 80.0f + 200.0f * 200.0f;
    bool directions[2][2] = {};
    bool saw_shallow_angle = false;
    bool saw_steep_angle = false;

    // Fixed seeds keep this test repeatable without requiring a specific random sequence.
    for (std::uint32_t seed = 1000; seed <= 100000; seed += 1000) {
        Game game;
        pong::try_serve(game, Direction::NONE, true, seed);
        const float vx = game.ball_horizontal_velocity;
        const float vy = game.ball_vertical_velocity;

        assert(std::fabs(vx) >= 80.0f && std::fabs(vx) <= 200.0f);
        assert(std::fabs(vy) >= 80.0f && std::fabs(vy) <= 200.0f);
        assert(std::fabs(vx * vx + vy * vy - expected_speed_squared) < 0.01f);
        directions[vx > 0][vy > 0] = true;
        if (std::fabs(vx) > std::fabs(vy)) saw_shallow_angle = true;
        if (std::fabs(vx) < std::fabs(vy)) saw_steep_angle = true;
    }
    assert(directions[0][0] && directions[0][1] && directions[1][0] && directions[1][1]);
    assert(saw_shallow_angle && saw_steep_angle);
}

void test_horizontal_movement() {
    const Game start;
    Game right = game_with_ball_velocity(80.0f, 0.0f);
    Game left = game_with_ball_velocity(-80.0f, 0.0f);

    pong::update(right, Direction::NONE, 0.25f);
    pong::update(left, Direction::NONE, 0.25f);

    expect_ball_at("moving right", right, start.ball_x + 20.0f, start.ball_y);
    expect_ball_at("moving left", left, start.ball_x - 20.0f, start.ball_y);
}

void test_diagonal_movement(Direction input, const char* name) {
    Game game = game_with_ball_velocity(80.0f, -40.0f);
    const Game start = game;

    pong::update(game, input, 0.25f);

    expect_ball_at(name, game, start.ball_x + 20.0f, start.ball_y - 10.0f);
}

void test_zero_elapsed_time() {
    Game game = game_with_ball_velocity(-80.0f, 40.0f);
    game.ball_y = pong::court_top; // Still touching the wall, already moving away.
    game.left_y = pong::court_top;
    game.ball_x = pong::paddle_inset + pong::paddle_width;
    const Game start = game;

    pong::update(game, Direction::DOWN, 0.0f);

    expect_ball_at("zero elapsed time", game, start.ball_x, start.ball_y);
    assert(game.ball_horizontal_velocity == start.ball_horizontal_velocity);
    assert(game.ball_vertical_velocity == start.ball_vertical_velocity);
}

void test_fractional_movement_accumulates() {
    const Game start = game_with_ball_velocity(2.0f, 1.0f);
    Game one_step = start;
    Game four_steps = start;

    pong::update(one_step, Direction::NONE, 1.0f);
    for (int i = 0; i < 4; ++i) {
        pong::update(four_steps, Direction::NONE, 0.25f);
    }

    // Both runs should reach the same position, even with subpixel steps.
    const float expected_x = start.ball_x + 2.0f;
    const float expected_y = start.ball_y + 1.0f;
    expect_ball_at("one 1 s step", one_step, expected_x, expected_y);
    expect_ball_at("four 0.25 s steps", four_steps, expected_x, expected_y);
}

void test_wall_bounces() {
    constexpr float top = pong::court_top;
    constexpr float bottom = pong::court_bottom - pong::ball_size;

    struct Case {
        const char* name;
        float start_y;
        float start_vy;
        float expected_y;
        float expected_vy;
    };

    // At 40 pixels per second, each quarter-second step travels 10 pixels.
    constexpr Case cases[] = {
        {"approaching top",     top + 11,    -40, top + 1,     -40},
        {"touching top",        top + 10,    -40, top,          40},
        {"overshooting top",    top + 4,     -40, top,          40},
        {"leaving top",         top,          40, top + 10,     40},
        {"approaching bottom",  bottom - 11,  40, bottom - 1,   40},
        {"touching bottom",     bottom - 10,  40, bottom,      -40},
        {"overshooting bottom", bottom - 4,   40, bottom,      -40},
        {"leaving bottom",      bottom,      -40, bottom - 10, -40},
    };

    for (const Case& test : cases) {
        Game game = game_with_ball_velocity(80.0f, test.start_vy);
        game.ball_y = test.start_y;
        const float start_x = game.ball_x;

        pong::update(game, Direction::NONE, 0.25f);

        expect_ball_at(test.name, game, start_x + 20.0f, test.expected_y);
        if (game.ball_horizontal_velocity != 80.0f || game.ball_vertical_velocity != test.expected_vy) {
            std::fprintf(stderr, "FAIL %s: expected velocity (80, %.1f), got (%.1f, %.1f)\n",
                         test.name, test.expected_vy,
                         game.ball_horizontal_velocity, game.ball_vertical_velocity);
            ++failures;
        }
    }
}

void test_paddle_collisions() {
    struct Case {
        const char* name;
        float start_x, start_y;
        float vx, vy;
        float expected_x, expected_vx;
        Direction input = Direction::NONE;
    };

    // The ball touches the left face at X = 30 and the right face at X = 282.
    // Both paddles initially span rows 102 through 137. Each step lasts 0.25 s.
    constexpr Case cases[] = {
        //                           X    Y    VX   VY   end X   end VX
        {"left center",             50, 116,  -80,   0,     30,     80},
        {"right center",           262, 116,   80,   0,    282,    -80, Direction::UP},
        {"save before exit",        40, 116, -200,   0,     30,    200},
        {"one pixel at top",        34,  95,  -80,   0,     30,     80},
        {"touching top corner",     34,  94,  -80,   0,     14,    -80},
        // Start at the right face so the computer has no time to react.
        {"one pixel at bottom",    282, 137,   80,   0,    282,    -80},
        {"touching bottom corner", 282, 138,   80,   0,    302,     80},
        {"past left paddle",        29, 116,  -80,   0,      9,    -80},
        {"past right paddle",      283, 116,   80,   0,    303,     80},
        {"one pixel on left",       13, 116,  -80,   0,     -7,    -80},
        {"one pixel on right",     299, 116,   80,   0,    319,     80},
        {"leaving left paddle",     30, 116,   80,   0,     50,     80},
        {"leaving right paddle",   282, 116,  -80,   0,    262,    -80},

        // These shots cross halfway through the step. Only overlap at that instant counts.
        {"diagonal hit",            40,  90,  -80, 200,     30,     80},
        {"diagonal miss",          272,  45,   80, 200,    292,     80},
        {"moving paddle reaches",   40,  80,  -80,   0,     30,     80, Direction::UP},
        {"moving paddle too late",  40,  65,  -80,   0,     20,    -80, Direction::UP},
        // At 0.125 s the computer's top is Y = 83.25. Only the first shot overlaps it.
        {"computer reaches",       272,  80,   80,   0,    282,    -80},
        {"computer too late",      272,  70,   80,   0,    292,     80},
    };

    for (const Case& test : cases) {
        Game game = game_with_ball_velocity(test.vx, test.vy);
        game.ball_x = test.start_x;
        game.ball_y = test.start_y;

        pong::update(game, test.input, 0.25f);

        assert(game.blue_points == 0 && game.red_points == 0);
        const bool computer_hit = test.vx > 0 && test.expected_vx < 0;
        assert(game.computer_returns == (computer_hit ? 1 : 0));
        expect_ball_at(test.name, game, test.expected_x, test.start_y + test.vy * 0.25f);
        if (game.ball_horizontal_velocity != test.expected_vx || game.ball_vertical_velocity != test.vy) {
            std::fprintf(stderr, "FAIL %s: expected velocity (%.1f, %.1f), got (%.1f, %.1f)\n",
                         test.name, test.expected_vx, test.vy,
                         game.ball_horizontal_velocity, game.ball_vertical_velocity);
            ++failures;
        }
    }
}

void test_simultaneous_wall_and_paddle_hit() {
    Game game = game_with_ball_velocity(-80.0f, -40.0f);
    game.left_y = pong::court_top;
    game.ball_x = 50.0f;
    game.ball_y = pong::court_top + 10.0f;

    // Both axes reach a boundary at the same instant.
    pong::update(game, Direction::NONE, 0.25f);
    expect_ball_at("wall and paddle", game, 30.0f, pong::court_top);
    assert(game.ball_horizontal_velocity == 80.0f);
    assert(game.ball_vertical_velocity == 40.0f);

    pong::update(game, Direction::NONE, 0.25f);
    expect_ball_at("leaving both surfaces", game, 50.0f, pong::court_top + 10.0f);
}

void test_scoring_and_reset() {
    const Game start;
    Game game;
    game.left_y = 60.0f;
    game.right_y = 140.0f;

    struct Miss {
        float start_x, vx;
        int expected_blue, expected_red;
    };
    // Each shot travels 20 pixels. The first two finish exactly off-screen.
    constexpr Miss misses[] = {
        { 12, -80, 0, 1},
        {300,  80, 1, 1},
        {  9, -80, 1, 2},
        {305,  80, 2, 2},
    };
    for (const Miss& miss : misses) {
        game.computer_returns = 3;
        game.ball_x = miss.start_x;
        game.ball_horizontal_velocity = miss.vx;
        game.ball_vertical_velocity = 40.0f;
        pong::update(game, Direction::NONE, 0.25f);

        assert(game.blue_points == miss.expected_blue && game.red_points == miss.expected_red);
        assert(game.computer_returns == 0);
        expect_ball_at("reset after miss", game, start.ball_x, start.ball_y);
        assert(game.ball_horizontal_velocity == 0.0f && game.ball_vertical_velocity == 0.0f);
        assert(game.left_y == 60.0f && game.right_y == 140.0f);
    }

    // Waiting for the next serve must not award the same point again.
    for (int frame = 0; frame < 60; ++frame) {
        pong::update(game, Direction::NONE, 1.0f / 60.0f);
    }
    expect_ball_at("waiting after miss", game, start.ball_x, start.ball_y);
    pong::try_serve(game, Direction::NONE, true, 456);
    assert(game.ball_horizontal_velocity != 0.0f && game.ball_vertical_velocity != 0.0f);
    assert(game.blue_points == 2 && game.red_points == 2);
}

} // namespace

int main() {
    test_paddle_movement();
    test_computer_paddle();
    test_computer_slowdown();
    test_serve_controls();
    test_serve_velocities();
    test_horizontal_movement();

    // The ball should follow the same path for every paddle input.
    test_diagonal_movement(Direction::NONE, "diagonal with stationary paddle");
    test_diagonal_movement(Direction::UP, "diagonal with paddle moving up");
    test_diagonal_movement(Direction::DOWN, "diagonal with paddle moving down");

    test_zero_elapsed_time();
    test_fractional_movement_accumulates();
    test_wall_bounces();
    test_paddle_collisions();
    test_simultaneous_wall_and_paddle_hit();
    test_scoring_and_reset();

    if (failures != 0) {
        return EXIT_FAILURE;
    }
    std::puts("Game tests passed.");
}
