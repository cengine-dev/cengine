#include <cengine/navigation3d/Follower.hpp>

#include <cmath>
#include <utility>

namespace cengine::navigation3d {

std::optional<Vec3> Follower::aim(const NavMap& map, const Vec3& feet, const Vec3& goal)
{
    if (wait <= 0.0f)
    {
        wait = interval;
        if (Path found = map.path(feet, goal); !found.points.empty())
        {
            path = std::move(found);
            next = 0;
        }
    }

    auto& points = path.points;
    if (path.reaches && !points.empty())
    {
        points.back() = goal; // que anda entre uma pergunta e outra
    }
    while (next < points.size() && std::hypot(points[next].x - feet.x, points[next].z - feet.z) < arrive)
    {
        ++next;
    }
    return next < points.size() ? std::optional(points[next]) : std::nullopt;
}

} // namespace cengine::navigation3d
