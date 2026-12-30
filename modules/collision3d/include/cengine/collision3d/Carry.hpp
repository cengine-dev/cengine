#pragma once

#include <cengine/collision3d/Shapes.hpp>

#include <cstddef>
#include <optional>
#include <span>

// O chao que se move: elevador, plataforma, rampa que anda. EXPERIMENTAL.
//
// A cada passo, nesta ordem:
//
//     const Mover anda[] = { { .box = 7, .by = velocidade * dt } };
//     corpo = corpo + carry(emPe(corpo), solidos, anda).displacement; // 1. leva os corpos
//     caixas[7] = ...                                                 // 2. os blocos andam
//     walk(...)                                                       // 3. os corpos andam, como sempre
//
// Fora da ordem, quem esta em cima fica um passo para tras do chao, e treme.

namespace cengine::collision3d {

/// Um solido que vai andar neste passo. So anda: nao gira.
struct Mover
{
    std::size_t box = 0;        ///< qual, na lista dele
    Vec3        by = {};        ///< quanto anda **neste passo**, e nao por segundo
    bool        turned = false; ///< a lista e `Solids::turned`, e nao `Solids::boxes`
};

struct Ride
{
    Vec3                       displacement = {}; ///< quanto o corpo e levado
    std::optional<std::size_t> on;                ///< qual dos `movers` o leva. Nenhum: o chao dele nao anda
};

/// Quanto levar uma capsula em pe para ela ir junto com o que a apoia. `solids` e o lugar
/// **antes** de os blocos andarem, com eles dentro.
///
/// Leva quem o `walk` diria estar no chao em cima do bloco: use o mesmo `maxSlope`. Apoiado em
/// dois, vale o que o deixa mais alto, e entre iguais o que esta mais sob o centro.
///
/// O que e parado segura: levado contra uma parede, o corpo fica nela, e o chao passa por baixo.
/// O que anda nao segura nem empurra aqui.
///
/// Quem pula, ou sai andando, **nao** leva a velocidade do chao. Se o jogo quiser, ela e
/// `displacement / dt`.
[[nodiscard]] Ride carry(const Capsule& capsule, const Solids& solids, std::span<const Mover> movers,
                         float maxSlope = 0.785398f);

} // namespace cengine::collision3d
