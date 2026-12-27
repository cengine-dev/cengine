#pragma once

#include <cengine/collision3d/Shapes.hpp>

#include <span>

// Levar uma capsula pelo mundo, deslizando nas paredes. **EXPERIMENTAL**
// (ADR 0004).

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
/// Nao ha chao nem gravidade. Contra uma caixa mais baixa que o raio, a ponta
/// redonda **sobe** nela; quem anda no plano usa caixas mais altas que o raio.
///
/// Raio zero ou negativo, ou deslocamento infinito, devolve zero.
[[nodiscard]] Vec3 slide(const Capsule& capsule, const Vec3& displacement, std::span<const Aabb> solids);

} // namespace cengine::collision3d
