#pragma once

#include <cengine/collision3d/Index.hpp>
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
/// atras do que ja se achou sai barato. `radius`: o quanto a pergunta engorda o raio.
template <typename Ask>
std::optional<RayHit> nearestOf(Ray ray, const float radius, const Solids& solids, const Ask& ask)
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
    const Vec3 direction = solids.index && solids.index->fits(solids) ? math3d::normalized(ray.direction) : Vec3{};
    if (dot(direction, direction) > 0.0f)
    {
        // Aqui eles vem do mais perto, e nao na ordem da lista: no empate vale o primeiro dela.
        std::uint32_t    owner = 0;
        const std::size_t straight = solids.boxes.size();
        solids.index->along(ray.origin, direction, radius, ray.maxDistance, [&](const std::uint32_t which, const float limit) {
            const auto hit = which < straight ? ask(ray, solids.boxes[which]) : ask(ray, solids.turned[which - straight]);
            if (hit && (!nearest || hit->distance < nearest->distance || (hit->distance == nearest->distance && which < owner)))
            {
                nearest = hit;
                owner = which;
                ray.maxDistance = hit->distance;
                return hit->distance;
            }
            return limit;
        });
    }
    else
    {
        look(solids.boxes);
        look(solids.turned);
    }
    if (!solids.terrain.empty())
    {
        keepNearest(nearest, ask(ray, solids.terrain));
    }
    return nearest;
}

} // namespace cengine::collision3d
