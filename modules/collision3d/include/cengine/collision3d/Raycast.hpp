#pragma once

#include <cengine/collision3d/Shapes.hpp>

#include <optional>

// O que um raio acerta primeiro, numa forma ou num lugar inteiro.

namespace cengine::collision3d {

struct RayHit
{
    float distance = 0.0f; ///< em unidades de mundo, a partir da origem
    Vec3  point = {};
    Vec3  normal = {}; ///< unitaria, para fora da forma
};

// `nullopt` quando erra, quando a forma esta alem de `maxDistance`, ou quando a
// direcao e zero.
//
// **Raio que nasce dentro acerta na hora**: distancia zero, normal contra o raio.

[[nodiscard]] std::optional<RayHit> raycast(const Ray& ray, const Capsule& capsule);
[[nodiscard]] std::optional<RayHit> raycast(const Ray& ray, const Aabb& box);
[[nodiscard]] std::optional<RayHit> raycast(const Ray& ray, const Obb& box);
[[nodiscard]] std::optional<RayHit> raycast(const Ray& ray, const Terrain& terrain);

/// O mais proximo. **No empate vale a primeira da lista**: as retas, as giradas, o terreno.
[[nodiscard]] std::optional<RayHit> raycast(const Ray& ray, const Solids& solids);

} // namespace cengine::collision3d
