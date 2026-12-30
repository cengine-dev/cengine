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
// O chao e uma caixa como as outras, uma rampa e uma caixa girada, e um morro e o `Terrain`.

namespace cengine::collision3d {

struct Walk
{
    Vec3  displacement = {};       ///< o que coube
    float verticalVelocity = 0.0f; ///< a que entrou, ou zero se pousou ou bateu a cabeca
    bool  grounded = false;        ///< ha chao sob os pes no fim. Subindo, nunca
    float stepped = 0.0f;          ///< da altura que mudou, o que foi degrau, e nao rampa nem queda. E do `stepLag`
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
/// **Rampa:** bloco girado com ate `maxSlope` radianos de inclinacao e chao.
/// Visto de cima, sobe-se e desce-se na mesma velocidade do plano, e parado se fica parado.
/// Mais inclinado que isso e parede, e quem cai nele escorrega. Os pes ficam onde a ponta
/// redonda se apoia, um pouco acima da rampa: a 30 graus, 15% do raio.
///
/// **Terreno:** e como a rampa, e passa-se de um triangulo a outro sem tropecar na emenda. O que nele
/// passa de `maxSlope` barra sempre, por mais baixo que seja: degrau e so de bloco. Na borda da
/// grade, encoste o bloco vizinho rente a ela.
///
/// **Na beirada** o corpo fica firme ate o centro passar meio raio dela. Dai em diante
/// cai, e a ponta redonda escorrega pela quina. Na de um bloco girado ele desce em curva ate
/// a inclinacao passar de `maxSlope`.
///
/// Comecando dentro de uma caixa, primeiro ele e empurrado para fora.
///
/// Raio zero ou negativo, `dt` negativo ou velocidade infinita: nao anda.
[[nodiscard]] Walk walk(const Capsule& capsule, const Vec3& velocity, float dt, const Solids& solids,
                        float stepHeight = 0.0f, float maxSlope = 0.785398f);

/// Quanto o **desenho** fica acima ou abaixo da posicao, para a escada nao tremer:
///
///     atraso = stepLag(atraso, passo.stepped, dt);
///     desenhar(posicao + Vec3{ 0, atraso, 0 });
///
/// `climbed` e so o que se subiu ou desceu **por degraus**. Com a queda junto, quem pousa e
/// desenhado acima do chao por um instante; com a rampa, quem sobe e desenhado dentro dela.
///
/// O atraso some sozinho: com `sharpness` 11, em 0,1 s sobra um terco dele. Em quem
/// comeca noutro lugar, volta a zero.
[[nodiscard]] float stepLag(float lag, float climbed, float dt, float sharpness = 11.0f);

} // namespace cengine::collision3d
