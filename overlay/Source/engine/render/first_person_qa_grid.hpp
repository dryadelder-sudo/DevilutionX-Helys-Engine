#pragma once
#include "first_person_math.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace devilution::first_person {

// Choose the valid tile nearest each grid block's center. A sparse fixed
// lattice can miss a narrow corridor when every lattice point is a wall.
template<class Valid>
std::vector<Vec2> BuildQaGrid(int width, int height, int spacing, Valid valid)
{
    std::vector<Vec2> result;
    spacing = std::clamp(spacing, 1, 16);
    for (int x0 = 0; x0 < width; x0 += spacing) {
        for (int y0 = 0; y0 < height; y0 += spacing) {
            const int x1 = std::min(x0 + spacing, width);
            const int y1 = std::min(y0 + spacing, height);
            const double cx = (x0 + x1) * 0.5;
            const double cy = (y0 + y1) * 0.5;
            double best = std::numeric_limits<double>::infinity();
            Vec2 chosen {};
            for (int x = x0; x < x1; ++x) {
                for (int y = y0; y < y1; ++y) {
                    if (!valid(x, y)) continue;
                    const Vec2 p { x + 0.5, y + 0.5 };
                    const double dx = p.x - cx, dy = p.y - cy;
                    const double score = dx * dx + dy * dy;
                    if (score < best) { best = score; chosen = p; }
                }
            }
            if (best != std::numeric_limits<double>::infinity())
                result.push_back(chosen);
        }
    }
    return result;
}

struct QaRefinement {
    std::vector<Vec2> points;
    bool truncated = false;
};

// Scan each failing coarse camera and nearby walkable tiles once, nearest
// rings first. A bounded non-recursive pass cannot turn into a full scan.
template<class Valid>
QaRefinement BuildQaRefinement(int width, int height, const std::vector<Vec2> &issues,
    int radius, size_t limit, Valid valid)
{
    QaRefinement result;
    if (width <= 0 || height <= 0) return result;
    std::vector<bool> seen(static_cast<size_t>(width) * height);
    radius = std::clamp(radius, 0, 8);
    for (int ring = 0; ring <= radius; ++ring) {
        for (const Vec2 &issue : issues) {
            for (int dx = -ring; dx <= ring; ++dx) {
                for (int dy = -ring; dy <= ring; ++dy) {
                    if (std::max(std::abs(dx), std::abs(dy)) != ring) continue;
                    const int x = Tile(issue.x) + dx, y = Tile(issue.y) + dy;
                    if (x < 0 || x >= width || y < 0 || y >= height || !valid(x, y)) continue;
                    const size_t index = static_cast<size_t>(x) * height + y;
                    if (seen[index]) continue;
                    seen[index] = true;
                    if (result.points.size() == limit) {
                        result.truncated = true;
                        return result;
                    }
                    result.points.push_back({x + 0.5, y + 0.5});
                }
            }
        }
    }
    return result;
}

// -1 is the entire campaign, 0 is town, positive values are single levels.
inline int QaNextLevelChoice(int selected, int lastLevel)
{
    return selected >= lastLevel ? -1 : selected + 1;
}

inline bool QaReachedLastLevel(int current, int selected, int lastLevel)
{
    return current == (selected < 0 ? lastLevel : selected);
}

inline double QaHeading(int view, int headings)
{
    return 2 * Pi * view / headings;
}

} // namespace devilution::first_person
