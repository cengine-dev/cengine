#pragma once

#include <cengine/collision3d/Shapes.hpp>

#include <array>
#include <optional>

// Onde duas formas se apoiam. O `contact` diz por onde separa-las, e basta para um personagem. Um corpo que tomba
// precisa saber tambem **em que pontos** encosta: uma caixa no chao se apoia nos quatro cantos, e e por isso que fica
// em pe.
//
// E a base do `physics3d`. Num jogo, quase sempre se usa o `World` dele, e nao isto.

namespace cengine::collision3d {

struct Manifold
{
    struct Point
    {
        Vec3  at = {};       ///< no mundo, no meio do caminho entre as duas superficies
        float depth = 0.0f; ///< quanto uma entrou na outra ali. Negativa: ainda falta isso para tocar
    };

    /// Unitaria, e para fora da SEGUNDA forma, como no `Contact`.
    Vec3                 normal = { 0.0f, 1.0f, 0.0f };
    std::array<Point, 4> points = {};
    int                  count = 0;
};

// `nullopt` = mais longe uma da outra que `margin`. Com ela acima de zero aparecem tambem os pontos que ainda nao
// tocam: e o que deixa uma caixa pousar com os quatro cantos, e nao um por vez.
//
// Trocar a ordem dos argumentos inverte a normal.

[[nodiscard]] std::optional<Manifold> manifold(const Obb& a, const Obb& b, float margin = 0.0f);
[[nodiscard]] std::optional<Manifold> manifold(const Capsule& a, const Obb& b, float margin = 0.0f);
[[nodiscard]] std::optional<Manifold> manifold(const Capsule& a, const Capsule& b, float margin = 0.0f);

/// Contra um terreno cada ponto tem a sua inclinacao, e por isso a resposta e uma por ponto, com `count` 1. Junta a
/// `out`, ate `most`, e devolve quantas.
///
/// A caixa encosta com os cantos dela e com os pontos da grade que entram nela. Uma aresta dela atravessada numa
/// crista da grade, sem nenhum dos dois, passa.
int manifold(const Obb& a, const Terrain& b, float margin, Manifold* out, int most);
int manifold(const Capsule& a, const Terrain& b, float margin, Manifold* out, int most);

} // namespace cengine::collision3d
