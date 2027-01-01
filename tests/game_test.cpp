#include "game.hpp"

#include <cassert>
#include <cstdio>

int main() {
    pong::Game game;
    const float start = game.left_y;
    const pong::Input up{true, false};
    const pong::Input down{false, true};

    pong::update(game, {}, 0.1f);
    assert(game.left_y == start);

    pong::update(game, up, 0.1f);
    assert(game.left_y < start);
    pong::update(game, down, 0.1f);
    assert(game.left_y == start);

    pong::update(game, up, 2.0f);
    assert(game.left_y == pong::court_top);
    pong::update(game, down, 2.0f);
    assert(game.left_y + pong::paddle_height == pong::court_bottom);

    std::puts("Paddle tests passed.");
}
