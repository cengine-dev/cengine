#pragma once

#include <cengine/collision3d/Shapes.hpp>

#include <optional>

// O que um raio acerta primeiro numa forma.
//
// Contra varias formas, quem chama guarda o de menor `distance`.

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

/// **EXPERIMENTAL** (ADR 0004): a arena so tem golpe de perto e nao a usou. Fica
/// porque e a conta de mirar num corpo, vista na cena 3 do `diorama`.
[[nodiscard]] std::optional<RayHit> raycast(const Ray& ray, const Capsule& capsule);
[[nodiscard]] std::optional<RayHit> raycast(const Ray& ray, const Aabb& box);

} // namespace cengine::collision3d
