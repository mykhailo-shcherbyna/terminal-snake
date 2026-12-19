#ifndef GAME_H
#define GAME_H

#include <string_view>
#include <functional>
#include <algorithm>
#include <optional>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <thread>
#include <random>
#include <ranges>
#include <print>
#include <array>

#include "Terminal.h"
#include "Snake.h"
#include "Grid.h"

class Game
{
private:
    static constexpr unsigned width = 50;
    static constexpr unsigned height = 25;

    // Shown in the middle of the top wall
    static constexpr std::string_view title = " Terminal Snake ";
    static_assert(title.size() < width, "The title must fit in the top wall");

    tio::Listener mListener;
    Grid<width, height> mGrid;
    Snake mSnake;
    std::array<char, (width + 1) * height> mFrame;

    std::reference_wrapper<Point> mTreat;

    char& cell(const Point& point)
    {
        return mFrame[point.y * (width + 1) + point.x];
    }

    bool isSnake(const Point& point) const
    {
        return std::ranges::any_of(mSnake.getBody(), [&point](const Point& segment) { return segment == point; });
    }

    static bool isQuitKey(char key)
    {
        return key == 'q' || key == 'Q';
    }

    static std::optional<Direction> toDirection(char key)
    {
        switch (key)
        {
            case 'w': case 'W': return Direction::Up;
            case 's': case 'S': return Direction::Down;
            case 'a': case 'A': return Direction::Left;
            case 'd': case 'D': return Direction::Right;
            default:            return std::nullopt;
        }
    }

    // Picks a random free cell inside the walls.
    // There must be at least one free cell, otherwise this loops forever (see tick()).
    Point& randomPoint()
    {
        static std::mt19937 rng{std::random_device{}()};
        std::uniform_int_distribution<unsigned> x(1, width - 2);
        std::uniform_int_distribution<unsigned> y(1, height - 2);

        while (true)
        {
            Point& point = mGrid.at(x(rng), y(rng));
            if (!isSnake(point))
            {
                return point;
            }
        }
    }

    bool restart()
    {
        std::println("Press 'r' to restart or 'q' to quit.");

        while (!mListener.interrupted())
        {
            char command = mListener.key();
            if (command == 'r' || command == 'R')
            {
                mListener.clear();
                return true;
            }
            if (isQuitKey(command)) return false;

            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }

        return false;
    }

    // Plays one round. Returns false if the player quit in the middle of it.
    bool play()
    {
        using Clock = std::chrono::steady_clock;

        // Show the starting position before the first move
        draw();

        Clock::time_point nextTick = Clock::now();

        while (true)
        {
            // Sleep until a fixed point in time instead of for a fixed duration,
            // so the time spent drawing doesn't slow the game down.
            // If the game fell behind (a slow terminal), carry on from now instead of rushing to catch up.
            nextTick = std::max(nextTick + tickDuration(), Clock::now());
            std::this_thread::sleep_until(nextTick);

            if (!steerSnake())
            {
                return false;
            }

            // Checked before moving, so the head stops in front of the wall instead of being drawn over it
            if (wallAhead())
            {
                std::println("Game Over!");
                return true;
            }

            tick();
            draw();

            if (win())
            {
                std::println("You Win!");
                return true;
            }

            if (hitTail())
            {
                std::println("Game Over!");
                return true;
            }
        }
    }

    // Terminal cells are about twice as tall as they are wide, so a vertical move covers twice the distance.
    // Taking twice as long for it makes the snake look equally fast in every direction.
    std::chrono::milliseconds tickDuration() const
    {
        constexpr std::chrono::milliseconds horizontal{110};
        constexpr int cellHeightToWidth = 2;

        Direction direction = mSnake.getDirection();
        if (direction == Direction::Up || direction == Direction::Down)
        {
            return horizontal * cellHeightToWidth;
        }

        return horizontal;
    }

    // Reads the keys pressed since the last move. Returns false if the player wants to quit.
    bool steerSnake()
    {
        if (mListener.interrupted())
        {
            return false;
        }

        while (char key = mListener.key())
        {
            if (isQuitKey(key))
            {
                return false;
            }

            // Keys that don't turn the snake (a held key, a reverse, an unknown key) are skipped,
            // so they can't delay a real turn.
            // After one real turn, stop reading: the remaining keys wait for the next move.
            // Two turns in one move could reverse the snake into itself, e.g. Up then Left while moving Right.
            std::optional<Direction> direction = toDirection(key);
            if (direction && mSnake.setDirection(*direction))
            {
                break;
            }
        }

        return true;
    }

    Snake makeSnake()
    {
        return Snake(
            std::deque<std::reference_wrapper<Point>>{
                mGrid.at(3, 1), mGrid.at(2, 1), mGrid.at(1, 1)
            },
            Direction::Right
        );
    }

    void reset()
    {
        mSnake = makeSnake();
        mTreat = randomPoint();
        initializeFrame();
    }

    // The cell the head moves into on the next tick
    Point nextHead() const
    {
        const Point& head = mSnake.head();

        // The head never enters a wall, so the cell next to it is always inside the grid
        assert(!mGrid.isWall(head));

        unsigned x = head.x;
        unsigned y = head.y;

        switch (mSnake.getDirection())
        {
            case Direction::Up:    y -= 1; break;
            case Direction::Down:  y += 1; break;
            case Direction::Left:  x -= 1; break;
            case Direction::Right: x += 1; break;
        }

        return mGrid.at(x, y);
    }

    void tick()
    {
        const Point next = nextHead();
        mSnake.getBody().push_front(mGrid.at(next.x, next.y));

        if (!hitTreat())
        {
            cell(mSnake.getBody().back()) = ' ';
            mSnake.getBody().pop_back();
        }
        else if (!win()) // a snake that fills the whole arena leaves no free cell for a new treat
        {
            mTreat = randomPoint();
        }
    }

    // Arena cells the snake doesn't cover
    auto unoccupied() const
    {
        return mGrid.arena() | std::views::filter([this](const Point& point) { return !isSnake(point); });
    }

    bool win() const
    {
        auto free = unoccupied();
        return free.empty();
    }

    bool hitTreat() const
    {
        return mSnake.head() == mTreat;
    }

    bool hitTail() const
    {
        auto tail = mSnake.tail();
        return std::ranges::any_of(tail, [this](const Point& point) { return mSnake.hits(point); });
    }

    bool wallAhead() const
    {
        return mGrid.isWall(nextHead());
    }

    void initializeFrame()
    {
        mFrame.fill(' ');

        for (unsigned y = 0; y < height; ++y)
        {
            mFrame[y * (width + 1) + width] = '\n';
        }

        for (const Point& wall : mGrid.walls())
        {
            cell(wall) = '#';
        }

        // Write the title into the middle of the top wall, which is the first row of the frame
        std::ranges::copy(title, mFrame.begin() + (width - title.size()) / 2);

        cell(mTreat) = '*';
    }

    void updateFrame()
    {
        cell(mTreat) = '*';

        for (const Point& segment : mSnake.tail())
        {
            cell(segment) = 'o';
        }
        cell(mSnake.head()) = '@';
    }

    void draw()
    {
        updateFrame();

        // \033[H moves the cursor to the top-left corner, so the frame overwrites the previous one.
        // Clearing the whole screen before every frame would make it flicker.
        // \033[J clears everything below the frame, like the "Game Over!" message of the last round.
        std::print("\033[H{}\033[J", std::string_view(mFrame.data(), mFrame.size()));
        std::fflush(stdout);
    }

public:
    Game()
        : mListener{}
        , mGrid{}
        , mSnake(makeSnake())
        , mFrame{}
        , mTreat{randomPoint()}
    {
        initializeFrame();
    }

    void run()
    {
        // Throws if the input is not a terminal
        mListener.start();

        // Clears the screen and hides the cursor until run() returns
        tio::Screen screen{};

        while (play() && restart())
        {
            reset();
        }

        mListener.stop();
    }
};

#endif // GAME_H
