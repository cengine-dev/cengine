#pragma once

#include <cengine/math3d/Math.hpp>

#include <concepts>
#include <cstddef>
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

/// Uma caixa em qualquer posicao: rampa, muro na diagonal, bloco tombado. `half` e metade do
/// tamanho em cada eixo **dela**, e `rotation` tem de ser unitaria.
///
/// Custa quase tres vezes a `Aabb`. O que estiver reto continua melhor como `Aabb`.
struct Obb
{
    Vec3         center = {};
    Vec3         half = {};
    math3d::Quat rotation = {};
};

/// Um terreno: uma grade de pontos vista de cima, cada um com a sua altura.
///
/// O ponto (coluna, linha) fica em `origin + { coluna * cell, altura, linha * cell }`, e as
/// alturas vem linha a linha. Cada casa sao dois triangulos, cortados do ponto (0, 0) ao (1, 1)
/// dela: **a malha que se ve tem de cortar igual.**
///
/// Tudo o que esta embaixo e solido, sem fundo. Fora da grade nao ha nada, e a beirada nao tem
/// parede: feche-a com blocos. Uma grade sem ao menos 2 x 2 pontos nao existe.
///
/// So **aponta** para as alturas. O custo e o das casas em volta, e nao o do terreno inteiro.
struct Terrain
{
    std::span<const float> heights;
    int                    columns = 0; ///< pontos ao longo de X
    int                    rows = 0;    ///< pontos ao longo de Z
    float                  cell = 1.0f; ///< a distancia entre dois pontos vizinhos
    Vec3                   origin = {}; ///< o canto de menor X e Z. O `y` soma a todas as alturas

    [[nodiscard]] constexpr bool empty() const
    {
        return columns < 2 || rows < 2 || !(cell > 0.0f) ||
               heights.size() < static_cast<std::size_t>(columns) * static_cast<std::size_t>(rows);
    }
};

/// A caixa reta em volta de um bloco girado.
[[nodiscard]] Aabb around(const Obb& box);

class Index; // em Index.hpp

/// Tudo o que e solido num lugar. So **aponta** para as listas, que sao de quem chama.
///
/// Uma lista de `Aabb` vira isto sozinha: quem nao tem bloco girado nao precisa saber que
/// ele existe, nem paga por ele.
///
/// Com muitos blocos, de tambem um `Index`: a resposta e a mesma, sem olhar os que estao longe.
struct Solids
{
    std::span<const Aabb> boxes;
    std::span<const Obb>  turned;
    Terrain               terrain; ///< vazio, nao custa nada
    const Index*          index = nullptr; ///< opcional. Se um bloco mudar de lugar, avise-o

    Solids() = default;

    template <class Boxes>
        requires std::convertible_to<const Boxes&, std::span<const Aabb>>
    Solids(const Boxes& straight, const std::span<const Obb> leaning = {}, const Terrain& ground = {},
           const Index* where = nullptr)
        : boxes(straight), turned(leaning), terrain(ground), index(where)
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
