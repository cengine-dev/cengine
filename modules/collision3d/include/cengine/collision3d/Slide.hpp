#pragma once

#include <cengine/collision3d/Shapes.hpp>

// Levar uma capsula pelo mundo, deslizando nas paredes.

namespace cengine::collision3d {

/// Tenta andar `displacement` e devolve **o deslocamento que coube**. O que
/// aponta para dentro da parede se perde; o que corre ao longo dela fica.
///
/// **Nunca atravessa**, por mais rapido que va ou mais fina que seja a caixa: o
/// caminho e dividido em passos menores que o raio. Onde ela nao cabe, para.
///
/// Comecando ja dentro de uma caixa, primeiro ela e empurrada para fora, mesmo
/// com `displacement` zero.
///
/// Nao ha chao nem gravidade: para isso ha o `walk`. Contra uma caixa mais baixa que o raio, a ponta
/// redonda **sobe** nela; quem anda no plano usa caixas mais altas que o raio.
///
/// Num bloco inclinado ela tambem sobe ou desce, pelo mesmo motivo.
///
/// Raio zero ou negativo, ou deslocamento infinito, devolve zero.
[[nodiscard]] Vec3 slide(const Capsule& capsule, const Vec3& displacement, const Solids& solids);

} // namespace cengine::collision3d
