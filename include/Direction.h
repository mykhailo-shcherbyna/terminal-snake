#ifndef DIRECTION_H
#define DIRECTION_H

#include <utility>

enum class Direction
{
    Up, Down, Left, Right
};

constexpr Direction opposite(Direction direction)
{
    switch (direction)
    {
        case Direction::Up:    return Direction::Down;
        case Direction::Down:  return Direction::Up;
        case Direction::Left:  return Direction::Right;
        case Direction::Right: return Direction::Left;
    }
    std::unreachable();
}

#endif // DIRECTION_H
