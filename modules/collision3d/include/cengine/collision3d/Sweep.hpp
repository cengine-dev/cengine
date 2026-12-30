#pragma once

#include <cengine/collision3d/Raycast.hpp>

#include <optional>

// Onde uma esfera que anda em linha reta encosta primeiro. E o raio com
// espessura: a bola de fogo, a flecha, tudo que e rapido demais para so olhar
// onde esta a cada passo.
//
//     const Ray passo = { bola, velocidade, length(velocidade) * dt };
//     if (const auto toque = sweep(passo, kRaio, paredes))
//         bola = bola + normalized(velocidade) * toque->distance; // parou encostada
//
// Contra um alvo que TAMBEM anda, tire o movimento dele do da esfera: o caminho e
// `velocidade - velocidadeDoAlvo`, com o alvo onde estava no comeco do passo.

namespace cengine::collision3d {

// O `RayHit` vem com outra leitura: `distance` e quanto o CENTRO da esfera andou,
// `point` e onde ela toca, na superficie do alvo, e `normal` aponta do alvo para a
// esfera.
//
// O resto e o `raycast`: `nullopt` quando erra, encostar conta, e quem comeca
// encostado acerta na hora, com a normal contra o movimento. Raio zero ou negativo
// E o `raycast`.

[[nodiscard]] std::optional<RayHit> sweep(const Ray& path, float radius, const Capsule& capsule);
[[nodiscard]] std::optional<RayHit> sweep(const Ray& path, float radius, const Aabb& box);
[[nodiscard]] std::optional<RayHit> sweep(const Ray& path, float radius, const Obb& box);
[[nodiscard]] std::optional<RayHit> sweep(const Ray& path, float radius, const Terrain& terrain);

/// O mais proximo. **No empate vale a primeira da lista**: as retas, as giradas, o terreno.
[[nodiscard]] std::optional<RayHit> sweep(const Ray& path, float radius, const Solids& solids);

} // namespace cengine::collision3d
