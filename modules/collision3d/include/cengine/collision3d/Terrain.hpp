#pragma once

#include <cengine/collision3d/Shapes.hpp>

#include <optional>

namespace cengine::collision3d {

/// A altura do terreno neste lugar, em unidades de mundo: para pousar nele uma arvore, uma pedra,
/// um inimigo que nasce. `nullopt` fora da grade.
[[nodiscard]] std::optional<float> heightAt(const Terrain& terrain, float x, float z);

} // namespace cengine::collision3d
