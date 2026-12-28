#pragma once

#include <cengine/math3d/Math.hpp>

// A pose de um objeto no mundo, e como prender um objeto a outro.
//
// ## O que NAO esta aqui, e e de proposito
//
// Nao ha grafo de cena: ninguem guarda quem e filho de quem, e nada se atualiza
// sozinho. Prender e uma conta que o jogo faz quando quer:
//
//     const Mat4 corpo  = matrix(jogador);
//     const Mat4 espada = attach(corpo, punho);
//
// O pai entra como MATRIZ, e nao como `Transform`, por dois motivos: serve
// qualquer pai (inclusive uma junta de esqueleto), e o resultado da composicao
// nem sempre cabe num `Transform` — escala desigual no pai com filho girado
// entorta o filho, e posicao/rotacao/escala nao descrevem um objeto torto.

namespace cengine::math3d {

/// Posicao, rotacao e escala. O padrao e a origem, sem giro, tamanho 1.
///
/// **Escala negativa espelha a malha**, e o descarte de faces passa a esconder a
/// frente. Este modulo faz a conta; quem desenha e que nao suporta.
struct Transform
{
    Vec3 position = {};
    Quat rotation = {};
    Vec3 scale = { 1.0f, 1.0f, 1.0f };
};

/// A matriz do objeto: escala, depois gira, depois move.
[[nodiscard]] Mat4 matrix(const Transform& transform);

/// A matriz de mundo de um filho preso a um pai. `local` e a pose do filho
/// vista de dentro do pai; o filho acompanha posicao, giro e escala dele.
///
/// **EXPERIMENTAL** (ADR 0004), com o `position`: a espada da arena faz parte do
/// modelo e nao precisou deles. Ficam porque e como se poe um objeto que troca na
/// mao de um corpo, visto na cena 2 do `diorama`.
[[nodiscard]] Mat4 attach(const Mat4& parentWorld, const Transform& local);

/// Onde a origem do objeto esta, no mundo.
[[nodiscard]] Vec3 position(const Mat4& world);

} // namespace cengine::math3d
