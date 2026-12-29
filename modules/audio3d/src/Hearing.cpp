#include <cengine/audio3d/Hearing.hpp>

#include <algorithm>
#include <cmath>

namespace cengine::audio3d {

Heard hear(const Listener& listener, const Source& source)
{
    const Vec3  offset = source.position - listener.position;
    const float distance = math3d::length(offset);
    // Escrito para o NaN cair aqui: toda comparacao com ele e falsa.
    if (!(source.range > 0.0f) || !(distance < source.range) || !std::isfinite(source.range) ||
        !std::isfinite(source.nearRange))
    {
        return {};
    }

    const float nearRange = std::clamp(source.nearRange, 0.0f, source.range);
    float       volume = 1.0f;
    if (distance > nearRange)
    {
        const float left = (source.range - distance) / (source.range - nearRange);
        volume = left * left;
    }

    // Com `distance` sozinho no divisor, um som em cima de quem ouve pularia de um lado ao
    // outro a cada passo.
    const float side = math3d::dot(offset, math3d::normalized(listener.right)) / std::hypot(distance, nearRange);
    return { volume, std::isfinite(side) ? std::clamp(side, -1.0f, 1.0f) : 0.0f };
}

} // namespace cengine::audio3d
