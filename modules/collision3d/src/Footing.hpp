#pragma once

#include <cengine/collision3d/Contact.hpp>

#include <optional>

// Interno: o que o `walk` pergunta ao terreno. `upright` e o `y` da normal do chao mais inclinado em
// que se anda.

namespace cengine::collision3d {

/// O centro de uma esfera que desce a prumo ate descansar no terreno, em algum lugar em que se
/// anda. So conta se os pes ficarem de `lowest` a `highest`.
[[nodiscard]] std::optional<float> restingFeet(const Terrain& terrain, float x, float z, float radius, float upright,
                                               float lowest, float highest);

/// O pior contato do corpo em pe com o terreno. Com `floorsToo` falso, so com o que e ingreme
/// demais para andar; com ele, tambem com o chao, se passar de `skin`.
[[nodiscard]] std::optional<Contact> steepest(const Terrain& terrain, const Capsule& body, float upright, float skin,
                                              bool floorsToo);

} // namespace cengine::collision3d
