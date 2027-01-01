#include "game.hpp"

#include <cassert>
#include <cstdio>

int main() {
    using pong::Direction;

    static_assert(static_cast<int>(Direction::UP) == -1);
    static_assert(static_cast<int>(Direction::NONE) == 0);
    static_assert(static_cast<int>(Direction::DOWN) == 1);

    static_assert(pong::direction_from_input(false, false) == Direction::NONE);
    static_assert(pong::direction_from_input(true, false) == Direction::UP);
    static_assert(pong::direction_from_input(false, true) == Direction::DOWN);
    static_assert(pong::direction_from_input(true, true) == Direction::NONE);

    pong::Game game;
    const float start = game.left_y;

    pong::update(game, Direction::NONE, 0.25f);
    assert(game.left_y == start);

    // At 150 pixels per second, a quarter second moves the paddle 37.5 pixels.
    pong::update(game, Direction::UP, 0.25f);
    assert(game.left_y == start - 37.5f);
    pong::update(game, Direction::DOWN, 0.25f);
    assert(game.left_y == start);

    pong::update(game, Direction::UP, 2.0f);
    assert(game.left_y == pong::court_top);
    pong::update(game, Direction::DOWN, 2.0f);
    assert(game.left_y + pong::paddle_height == pong::court_bottom);

    std::puts("Paddle tests passed.");
}
