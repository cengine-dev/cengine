#pragma once

#include <cstddef>
#include <span>

// A vez de cada um: dos muitos que querem golpear, so alguns golpeiam juntos.
//
//     std::vector<Turn> vezes(inimigos.size());             // uma por corpo, guardada de um passo ao outro
//     vezes[i].wants = perto && descansado || golpeando;    // cada um diz se quer
//     takeTurns(vezes, 2, dt);                              // uma vez por passo
//     if (vezes[i].has) ...                                 // este pode

namespace cengine::navigation3d {

struct Turn
{
    bool  wants = false;  ///< quer a vez agora, ou ainda a esta usando. Falso a devolve
    bool  has = false;    ///< esta com ela
    float waited = 0.0f;  ///< ha quanto tempo a quer sem te-la, em segundos
};

/// Da a vez a quem espera ha mais tempo, ate `atOnce` ao todo. Empatados, ao primeiro da lista.
///
/// Quem a tem fica com ela enquanto quiser, mesmo que `atOnce` diminua: um golpe no meio nao se corta.
inline void takeTurns(const std::span<Turn> turns, const std::size_t atOnce, const float dt)
{
    std::size_t taken = 0;
    for (Turn& t: turns)
    {
        t.has = t.has && t.wants;
        t.waited = t.wants && !t.has ? t.waited + dt : 0.0f;
        taken += t.has;
    }
    for (; taken < atOnce; ++taken)
    {
        Turn* next = nullptr;
        for (Turn& t: turns)
        {
            next = t.wants && !t.has && (next == nullptr || t.waited > next->waited) ? &t : next;
        }
        if (next == nullptr)
        {
            return;
        }
        next->has = true;
        next->waited = 0.0f;
    }
}

} // namespace cengine::navigation3d
