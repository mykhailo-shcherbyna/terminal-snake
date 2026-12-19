#ifndef POINT_H
#define POINT_H

struct Point
{
    unsigned int x;
    unsigned int y;

    bool operator==(const Point&) const = default;
};

#endif // POINT_H
