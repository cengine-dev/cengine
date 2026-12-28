#pragma once

#include <cengine/collision3d/Contact.hpp>

// De dentro do modulo: tirar um corpo de dentro das caixas, empurrao a empurrao. O
// `slide` e o `walk` usam o mesmo laco, e cada um diz o que e estar dentro.

namespace cengine::collision3d {

/// `deepest(offset)` devolve o pior contato do corpo levado ate ali, ou `nullopt`.
/// Empurra `offset` ate sobrar no maximo `tolerance`. False se nao coube.
template <class Deepest>
bool pushUntilFree(Vec3& offset, const float tolerance, const Deepest& deepest)
{
    // Quinas pedem mais de um empurrao: sair de uma parede pode entrar em outra.
    constexpr int kMaxPushes = 8;
    for (int i = 0; i < kMaxPushes; ++i)
    {
        const auto c = deepest(offset);
        if (!c || c->depth <= tolerance)
        {
            return true;
        }
        offset = offset + c->normal * c->depth;
    }
    const auto left = deepest(offset);
    return !left || left->depth <= tolerance;
}

} // namespace cengine::collision3d
