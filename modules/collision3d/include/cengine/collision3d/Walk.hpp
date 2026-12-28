#pragma once

#include <cengine/collision3d/Shapes.hpp>

#include <span>

// Um personagem com chao embaixo: anda, sobe escada, cai, pousa e bate a cabeca.
//
//     queda -= kGravidade * dt;                       // a gravidade e do jogo
//     const Walk passo = walk(corpo, { vx, queda, vz }, dt, caixas, 0.35f);
//     posicao = posicao + passo.displacement;
//     if (passo.grounded && queda < -kQueMachuca) ... // a que velocidade pousou
//     queda = passo.verticalVelocity;
//
// O chao e uma caixa como as outras.

namespace cengine::collision3d {

struct Walk
{
    Vec3  displacement = {};       ///< o que coube
    float verticalVelocity = 0.0f; ///< a que entrou, ou zero se pousou ou bateu a cabeca
    bool  grounded = false;        ///< ha chao sob os pes no fim. Subindo, nunca
};

/// Leva uma capsula **em pe** (veja `standing`) por `velocity * dt`.
///
/// Parede so empurra para os lados, e chao so segura por baixo. Nunca atravessa nenhum
/// dos dois, por mais rapido que va ou mais fina que seja a caixa.
///
/// **Degrau:** quem esta no chao sobe e desce andando o que diferir dele em ate
/// `stepHeight`, se couber em cima. Mais alto e parede, e mais fundo e queda. Com zero,
/// qualquer caixa e parede. Piso de degrau mais curto que meio raio pode barrar.
///
/// A altura muda depressa a cada degrau. Isso e exato, e quem suaviza e o desenho: veja
/// `stepLag`.
///
/// **Na beirada** o corpo fica firme ate o centro passar meio raio dela. Dai em diante
/// cai, e a ponta redonda escorrega pela quina.
///
/// Comecando dentro de uma caixa, primeiro ele e empurrado para fora.
///
/// Raio zero ou negativo, `dt` negativo ou velocidade infinita: nao anda.
[[nodiscard]] Walk walk(const Capsule& capsule, const Vec3& velocity, float dt, std::span<const Aabb> solids,
                        float stepHeight = 0.0f);

/// Quanto o **desenho** fica acima ou abaixo da posicao, para a escada nao tremer:
///
///     atraso = stepLag(atraso, andando ? passo.displacement.y : 0.0f, dt);
///     desenhar(posicao + Vec3{ 0, atraso, 0 });
///
/// `climbed` e so o que se subiu ou desceu **andando**: no ar, e no passo em que se pousa,
/// zero. Senao, quem cai e desenhado acima do chao por um instante.
///
/// O atraso some sozinho: com `sharpness` 11, em 0,1 s sobra um terco dele. Em quem
/// comeca noutro lugar, volta a zero.
[[nodiscard]] float stepLag(float lag, float climbed, float dt, float sharpness = 11.0f);

} // namespace cengine::collision3d
