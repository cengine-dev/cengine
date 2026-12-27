#pragma once

#include <cengine/collision3d/Shapes.hpp>

#include <optional>

// Duas formas se tocam? E por onde separa-las?
//
// **EXPERIMENTAL** (ADR 0004).
//
// ## Uma regra so para a borda: **encostar conta**
//
// Vale para todas as formas, e o contato sai com profundidade zero. No
// `collision2d` retangulo e circulo discordam nisso (task 31); aqui trocar a
// forma de um corpo nao muda a resposta na borda.

namespace cengine::collision3d {

struct Contact
{
    /// Unitaria. **Aponta para fora da SEGUNDA forma**: e para onde a primeira
    /// tem de ir para se soltar.
    Vec3 normal = { 0.0f, 1.0f, 0.0f };

    /// Quanto falta para soltar: `normal * depth` separa as duas. Zero quando so
    /// encostam.
    float depth = 0.0f;
};

// `nullopt` = nao se tocam. Trocar a ordem dos argumentos inverte a normal.
//
// Quando as formas estao tao sobrepostas que nao ha direcao (mesmo centro), sai
// uma normal qualquer que as separa: o contato nunca vem com normal zero.

[[nodiscard]] std::optional<Contact> contact(const Sphere& a, const Sphere& b);
[[nodiscard]] std::optional<Contact> contact(const Sphere& a, const Capsule& b);
[[nodiscard]] std::optional<Contact> contact(const Sphere& a, const Aabb& b);
[[nodiscard]] std::optional<Contact> contact(const Capsule& a, const Sphere& b);
[[nodiscard]] std::optional<Contact> contact(const Capsule& a, const Capsule& b);
[[nodiscard]] std::optional<Contact> contact(const Capsule& a, const Aabb& b);

} // namespace cengine::collision3d
