#pragma once

#include <cengine/navigation3d/NavMap.hpp>

#include <cstddef>
#include <optional>

// Um corpo atras de um destino que anda. Pergunta o caminho de tempos em tempos, e no meio
// segue os pontos:
//
//     seguidor.tick(dt);                                         // todo passo, ande ou nao
//     if (const auto mira = seguidor.aim(mapa, pes, jogador))
//         ... // um passo na direcao de `mira`, com o `walk`
//     else
//         ... // chegou, ou esta o mais perto que da

namespace cengine::navigation3d {

struct Follower
{
    float interval = 0.2f; ///< de quanto em quanto tempo pergunta de novo, em segundos
    float arrive = 0.05f;  ///< a esta distancia de um ponto, no plano, vai para o proximo
    /// Quanto falta para perguntar. Com muitos corpos, comece cada um com um valor: assim nao
    /// perguntam todos no mesmo passo.
    float       wait = 0.0f;
    Path        path = {};
    std::size_t next = 0; ///< a qual ponto do caminho vai

    void tick(const float dt) { wait -= dt; }

    /// Onde mirar agora. Nada se ja chegou, ou se nao da para chegar mais perto. No ar, ou fora
    /// do mapa, continua por onde ia.
    [[nodiscard]] std::optional<Vec3> aim(const NavMap& map, const Vec3& feet, const Vec3& goal);
};

} // namespace cengine::navigation3d
