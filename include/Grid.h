#ifndef GRID_H
#define GRID_H

#include <cassert>
#include <ranges>
#include <array>

#include "Point.h"

template<unsigned WIDTH, unsigned HEIGHT>
class Grid
{
private:
    std::array<std::array<Point, WIDTH>, HEIGHT> mPoints;

public:
    Grid()
    {
        // Automatically initialize every point with its exact grid coordinates
        for (unsigned y = 0; y < HEIGHT; ++y)
        {
            for (unsigned x = 0; x < WIDTH; ++x)
            {
                mPoints[y][x] = Point{x, y};
            }
        }
    }

    bool isWall(const Point& point) const
    {
        unsigned x = point.x;
        unsigned y = point.y;

        if (x == 0 || x + 1 == WIDTH) return true;
        if (y == 0 || y + 1 == HEIGHT) return true;

        return false;
    }

    auto arena() const
    {
        // std::views::join flattens the array of arrays into a single stream of Points
        auto points = mPoints | std::views::join;
        return std::views::filter(points, [this](const Point& point) { return !isWall(point); });
    }

    auto walls() const
    {
        // std::views::join flattens the array of arrays into a single stream of Points
        auto points = mPoints | std::views::join;

        return std::views::filter(points, [this](const Point& point) { return isWall(point); });
    }

    Point& at(unsigned x, unsigned y)
    {
        assert(x < WIDTH && y < HEIGHT);
        return mPoints[y][x];
    }

    const Point& at(unsigned x, unsigned y) const
    {
        assert(x < WIDTH && y < HEIGHT);
        return mPoints[y][x];
    }

    // Helpful getters for boundaries
    constexpr unsigned width() const { return WIDTH; }
    constexpr unsigned height() const { return HEIGHT; }
};

#endif // GRID_H
