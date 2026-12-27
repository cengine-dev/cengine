#pragma once

#include <cengine/math3d/Math.hpp>

#include <limits>

// As formas da colisao 3D. **EXPERIMENTAL** (ADR 0004).

namespace cengine::collision3d {

using math3d::Vec3;

struct Sphere
{
    Vec3  center = {};
    float radius = 0.0f;
};

/// Caixa alinhada aos eixos, pelos dois cantos. `min` tem de ser menor ou igual
/// a `max` em cada eixo.
struct Aabb
{
    Vec3 min = {};
    Vec3 max = {};
};

/// Tudo que esta a ate `radius` do segmento `a`-`b`. E a forma de um personagem:
/// nao tem quina para enroscar.
///
/// `a` e `b` sao os centros das pontas redondas, e nao os extremos do corpo.
struct Capsule
{
    Vec3  a = {};
    Vec3  b = {};
    float radius = 0.0f;
};

/// Uma capsula em pe, com `feet` no chao e `height` de altura total. Mais baixa
/// que duas vezes o raio, vira uma esfera.
[[nodiscard]] constexpr Capsule standing(const Vec3& feet, const float height, const float radius)
{
    const float top = height - radius > radius ? height - radius : radius;
    return { feet + Vec3{ 0.0f, radius, 0.0f }, feet + Vec3{ 0.0f, top, 0.0f }, radius };
}

struct Ray
{
    Vec3  origin = {};
    Vec3  direction = { 0.0f, 0.0f, -1.0f }; ///< nao precisa ser unitaria
    float maxDistance = std::numeric_limits<float>::infinity();
};

} // namespace cengine::collision3d
