#pragma once

#include <cengine/math3d/Math.hpp>

#include <concepts>
#include <limits>
#include <span>

// As formas da colisao 3D.

namespace cengine::collision3d {

using math3d::Vec3;

/// Caixa alinhada aos eixos, pelos dois cantos. `min` tem de ser menor ou igual
/// a `max` em cada eixo.
struct Aabb
{
    Vec3 min = {};
    Vec3 max = {};
};

/// **EXPERIMENTAL.** Uma caixa em qualquer posicao: rampa, muro na diagonal, bloco tombado. `half` e metade
/// do tamanho em cada eixo **dela**, e `rotation` tem de ser unitaria.
///
/// Custa quase tres vezes a `Aabb`. O que estiver reto continua melhor como `Aabb`.
struct Obb
{
    Vec3         center = {};
    Vec3         half = {};
    math3d::Quat rotation = {};
};

/// **EXPERIMENTAL.** Tudo o que e solido num lugar. So **aponta** para as listas, que sao de quem chama.
///
/// Uma lista de `Aabb` vira isto sozinha: quem nao tem bloco girado nao precisa saber que
/// ele existe, nem paga por ele.
struct Solids
{
    std::span<const Aabb> boxes;
    std::span<const Obb>  turned;

    Solids() = default;

    template <class Boxes>
        requires std::convertible_to<const Boxes&, std::span<const Aabb>>
    Solids(const Boxes& straight, const std::span<const Obb> leaning = {}) : boxes(straight), turned(leaning)
    {
    }
};

/// Tudo que esta a ate `radius` do segmento `a`-`b`. E a forma de um personagem:
/// nao tem quina para enroscar.
///
/// `a` e `b` sao os centros das pontas redondas, e nao os extremos do corpo. Com
/// os dois no mesmo ponto ela e uma esfera, e por isso nao ha uma forma so para ela.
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
