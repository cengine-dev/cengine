#include <cengine/collision3d/Slide.hpp>

#include "SlideAmong.hpp"

namespace cengine::collision3d {

Vec3 slide(const Capsule& capsule, const Vec3& displacement, const Solids& solids)
{
    return slideAmong(capsule, displacement, solids, [](std::size_t, bool) { return true; });
}

} // namespace cengine::collision3d
