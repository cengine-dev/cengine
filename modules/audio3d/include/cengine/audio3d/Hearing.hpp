#pragma once

#include <cengine/math3d/Math.hpp>

// Ouvindo daqui, com que volume e de que lado chega um som que esta ali?
//
//     const Listener jogador{ .position = posicao, .right = { 1, 0, 0 } };
//     const Heard    h = hear(jogador, { .position = tocha, .range = 6.0f });
//     tocar(Som::Estalo, h.volume, h.pan);
//
// Nao toca nada e nao guarda nada: num som que continua, e so perguntar de novo a cada
// quadro. Nao ha eco, parede no meio nem mudanca de tom.

namespace cengine::audio3d {

using math3d::Vec3;

/// EXPERIMENTAL (task 43), como tudo neste cabecalho: pode mudar ate a revisao do ciclo
/// do som.
///
/// Quem ouve. Num jogo visto de cima, e o **personagem** com os lados da **tela**: medido da
/// camera, tudo estaria longe.
struct Listener
{
    Vec3 position = {};
    Vec3 right = { 1.0f, 0.0f, 0.0f }; ///< o lado direito dele; nao precisa ter tamanho 1
};

struct Source
{
    Vec3  position = {};
    float range = 0.0f; ///< daqui em diante, silencio
    /// Ate aqui, volume cheio. Tambem e o tamanho do som para os lados: passar por dentro
    /// dele muda de lado aos poucos. Maior que `range`, vale `range`.
    float nearRange = 1.0f; // nao `near`: o Windows tem uma macro com esse nome
};

struct Heard
{
    float volume = 0.0f; ///< de 0 a 1
    float pan = 0.0f;    ///< de -1, so a esquerda, a 1, so a direita
};

/// O volume cai do cheio, em `nearRange`, ate zero, em `range`, sem degrau em nenhum dos dois:
/// na metade do caminho sobra um quarto. A altura conta como distancia, e nao tem lado: um
/// som bem acima vem do meio.
///
/// Alcance zero, negativo ou infinito, ou posicao que nao e um numero: silencio. Quem nao tem
/// lado direito ouve tudo do meio.
[[nodiscard]] Heard hear(const Listener& listener, const Source& source);

} // namespace cengine::audio3d
