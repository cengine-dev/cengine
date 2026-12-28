#pragma once

#include <cengine/collision3d/Shapes.hpp>

#include <span>

// Um personagem com chao embaixo: anda, cai, pousa e bate a cabeca.
//
//     queda -= kGravidade * dt;                       // a gravidade e do jogo
//     const Walk passo = walk(corpo, { vx, queda, vz }, dt, caixas);
//     posicao = posicao + passo.displacement;
//     if (passo.grounded && queda < -kQueMachuca) ... // a que velocidade pousou
//     queda = passo.verticalVelocity;
//
// O chao e uma caixa como as outras.

namespace cengine::collision3d {

/// EXPERIMENTAL (task 38): pode mudar ate a revisao do ciclo da altura.
struct Walk
{
    Vec3  displacement = {};       ///< o que coube
    float verticalVelocity = 0.0f; ///< a que entrou, ou zero se pousou ou bateu a cabeca
    bool  grounded = false;        ///< ha chao sob os pes no fim. Subindo, nunca
};

/// EXPERIMENTAL. Leva uma capsula **em pe** (veja `standing`) por `velocity * dt`.
///
/// Parede so empurra para os lados, e chao so segura por baixo: andar contra uma
/// caixa baixa nao sobe nela. Nunca atravessa nenhum dos dois, por mais rapido que va
/// ou mais fina que seja a caixa.
///
/// **Na beirada** o corpo fica firme ate o centro passar meio raio dela. Dai em diante
/// cai, e a ponta redonda escorrega pela quina.
///
/// Comecando dentro de uma caixa, primeiro ele e empurrado para fora.
///
/// Raio zero ou negativo, `dt` negativo ou velocidade infinita: nao anda.
[[nodiscard]] Walk walk(const Capsule& capsule, const Vec3& velocity, float dt, std::span<const Aabb> solids);

} // namespace cengine::collision3d
