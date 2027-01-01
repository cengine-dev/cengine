#pragma once

#include <cengine/navigation3d/NavMap.hpp>

#include <span>
#include <vector>

// Muitos atras de um so: em vez de todos no mesmo ponto, em fila, cada um vai para um lado dele.
//
//     const std::vector<Vec3> lugares = surround(mapa, jogador, pes);     // os pes de todos os que perseguem
//     for (std::size_t i = 0; i < inimigos.size(); ++i)
//         const auto mira = inimigos[i].trajeto.aim(mapa, pes[i], lugares[i]); // o `Follower` de sempre
//
// Nada fica guardado, e ninguem tem lugar marcado. Cada um mira o meio do espaco entre os dois vizinhos dele
// na roda: um so vai direto, e oito que chegam juntos abrem para os dois lados ate fechar o circulo, sem se
// cruzarem.

namespace cengine::navigation3d {

struct SurroundSettings
{
    float distance = 1.6f; ///< do meio do alvo ao meio de quem o cerca
    float gap = 0.9f;      ///< o menor espaco entre dois na roda. Quem nao couber espera em outra, `gap` mais longe
    float turn = 1.0f;     ///< quanto da roda se contorna de uma vez, em radianos. Mais que 1 corta caminho por dentro
};

/// Para onde cada um vai agora. Chame de novo a cada passo, ou umas cinco vezes por segundo.
///
/// Quem esta longe recebe um ponto da roda do lado dele. Onde ha parede, buraco ou beirada nao ha lugar, e os outros
/// dividem o que sobra. Quem nao tem lugar nenhum do seu lado vai direto ao alvo, e o caminho dele o traz.
///
/// Com o alvo fora do mapa, no meio de um pulo, todos vao direto.
[[nodiscard]] std::vector<Vec3> surround(const NavMap& map, const Vec3& target, std::span<const Vec3> bodies,
                                         const SurroundSettings& settings = {});

} // namespace cengine::navigation3d
