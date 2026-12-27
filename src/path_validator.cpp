#include "path_validator.h"

#include <cstddef>
#include <cstdlib>

bool validatePath(const GridMap& map, const std::vector<Point>& path, const Point& start, const Point& goal) {
    if (path.empty())  return false;
    
    if (path.front().r != start.r || path.front().c != start.c) return false;
    
    if (path.back().r != goal.r || path.back().c != goal.c) return false;

    for (const Point& p : path) {
        if (!map.isWalkable(p.r, p.c)) return false;
    }

    for (size_t i = 0; i + 1 < path.size(); ++i) {
        int dr = std::abs(path[i + 1].r - path[i].r);
        int dc = std::abs(path[i + 1].c - path[i].c);

        if (dr + dc != 1)  return false;
    }

    return true;
}
