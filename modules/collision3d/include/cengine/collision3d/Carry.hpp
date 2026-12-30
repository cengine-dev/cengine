#pragma once

#include <cengine/collision3d/Shapes.hpp>

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

// O que se move: elevador, plataforma, porta de correr, prensa.
//
// A cada passo, nesta ordem:
//
//     Mover anda[] = { { .box = 7, .by = velocidade * dt } };
//     const Ride r = carry(emPe(corpo), solidos, anda); // 1. leva e empurra os corpos
//     if (r.squeezedBy)
//         ...                                           //    nao coube: o jogo decide
//     corpo = corpo + r.displacement;
//     caixas[7] = ...                                   // 2. os blocos andam
//     walk(...)                                         // 3. os corpos andam, como sempre
//
// Fora da ordem, quem esta em cima fica um passo para tras do chao, e treme.
//
// **Quem fica espremido** o jogo resolve antes de o bloco andar. Ou o bloco para, e e o que faz o
// `carryOrStop`. Ou o corpo sai dali, porque morreu. Andando os dois, o bloco entra no corpo, e o
// `walk` o cospe para qualquer lado.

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
    Vec3                       displacement = {}; ///< quanto o corpo e levado e empurrado
    std::optional<std::size_t> on;                ///< qual dos `movers` o leva. Nenhum: o chao dele nao anda
    std::optional<std::size_t> squeezedBy;        ///< qual dos `movers` o espreme: ele nao tem para onde ir
};

/// Para onde vai uma capsula em pe quando os blocos em volta dela andam. `solids` e o lugar
/// **antes** de eles andarem, com eles dentro.
///
/// **Leva** quem o `walk` diria estar no chao em cima do bloco: use o mesmo `maxSlope`. Apoiado em
/// dois, vale o que o deixa mais alto, e entre iguais o que esta mais sob o centro. Levado contra
/// uma parede, o corpo fica nela, e o chao passa por baixo.
///
/// **Empurra** quem esta no caminho, e nunca passa por ele, por mais rapido que va. Contra uma
/// parede torta ou uma quina o corpo escorrega para o lado, e sobe no que for mais baixo que o raio.
///
/// **Espreme** quem nao tem saida: `squeezedBy` diz qual bloco, e `displacement` e so ate onde coube.
/// Entre dois quase paralelos, a menos de uns 15 graus, tambem conta como sem saida.
///
/// Quem pula, ou sai andando, **nao** leva a velocidade do chao. Se o jogo quiser, ela e
/// `displacement / dt`.
[[nodiscard]] Ride carry(const Capsule& capsule, const Solids& solids, std::span<const Mover> movers,
                         float maxSlope = 0.785398f);

/// O mesmo, para todos os corpos de uma vez, e com blocos que **param** diante de quem nao tem para
/// onde ir. O `by` do que parou volta zerado: ande os blocos com o que ficou em `movers`.
///
/// Uma resposta para cada corpo, na ordem deles, e nenhuma com `squeezedBy`. Deixe de fora quem nao
/// deve segurar um bloco, como um corpo caido, e pergunte por ele depois, com o `carry`.
[[nodiscard]] std::vector<Ride> carryOrStop(std::span<const Capsule> capsules, const Solids& solids, std::span<Mover> movers,
                                            float maxSlope = 0.785398f);

} // namespace cengine::collision3d
