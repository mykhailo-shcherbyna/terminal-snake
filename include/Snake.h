#ifndef SNAKE_H
#define SNAKE_H

#include <functional> // for std::reference_wrapper
#include <utility>
#include <ranges>
#include <deque>

#include "Direction.h"
#include "Point.h"

class Snake
{
private:
    // Holds non-owning references to externally managed Point objects
    std::deque<std::reference_wrapper<Point>> mBody;
    Direction mDirection;

public:
    // Constructor accepts external points by reference and initial direction
    Snake(
        std::deque<std::reference_wrapper<Point>> body,
        Direction direction
    )
        : mBody(std::move(body))
        , mDirection(direction)
    {}

    bool hits(const Point& point) const
    {
        return head() == point;
    }

    const Point& head() const
    {
        // .get() retrieves the underlying Point reference
        return mBody.front().get();
    }

    // Every segment except the head
    auto tail() const
    {
        return mBody | std::views::drop(1);
    }

    std::deque<std::reference_wrapper<Point>>& getBody()
    {
        return mBody;
    }

    const std::deque<std::reference_wrapper<Point>>& getBody() const
    {
        return mBody;
    }

    // Returns false if the direction didn't change: it is the same one, or a reverse into the snake's own body
    bool setDirection(Direction direction)
    {
        if (direction == mDirection) return false;
        if (direction == opposite(mDirection)) return false;
        mDirection = direction;
        return true;
    }

    Direction getDirection() const
    {
        return mDirection;
    }
};

#endif // SNAKE_H
