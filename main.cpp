#include <exception>
#include <cstdio>
#include <print>

#include "Game.h"

int main()
{
    try
    {
        Game game{};

        game.run();
    }
    catch (const std::exception& error)
    {
        std::println(stderr, "Terminal Snake: {}", error.what());
        return 1;
    }

    return 0;
}
