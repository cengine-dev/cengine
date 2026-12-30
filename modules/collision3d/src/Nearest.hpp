#pragma once

#include <cengine/collision3d/Raycast.hpp>

// Interno: a regra de quem fica quando varias formas respondem.

namespace cengine::collision3d {

/// No empate fica quem ja estava, ou seja, a primeira que respondeu.
inline void keepNearest(std::optional<RayHit>& nearest, const std::optional<RayHit>& hit)
{
    if (hit && (!nearest || hit->distance < nearest->distance))
    {
        nearest = hit;
    }
}

/// `ask(ray, box)` para cada caixa e para o terreno, encurtando o raio a cada toque: o que esta
/// atras do que ja se achou sai barato.
template <typename Ask>
std::optional<RayHit> nearestOf(Ray ray, const Solids& solids, const Ask& ask)
{
    std::optional<RayHit> nearest;
    const auto            look = [&](const auto& boxes) {
        for (const auto& box: boxes)
        {
            keepNearest(nearest, ask(ray, box));
            if (nearest)
            {
                ray.maxDistance = nearest->distance;
            }
        }
    };
    look(solids.boxes);
    look(solids.turned);
    if (!solids.terrain.empty())
    {
        keepNearest(nearest, ask(ray, solids.terrain));
    }
    return nearest;
}

} // namespace cengine::collision3d
