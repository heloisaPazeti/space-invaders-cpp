#pragma once

#include <SDL.h>

namespace Collision {

// Axis-aligned bounding box overlap test.
// Two boxes overlap when they overlap on BOTH axes at the same time.
// Boxes that only touch at an edge are not considered overlapping.
inline bool intersects(const SDL_FRect& a, const SDL_FRect& b) {
    return a.x < b.x + b.w && a.x + a.w > b.x &&
           a.y < b.y + b.h && a.y + a.h > b.y;
}

}  // namespace Collision
