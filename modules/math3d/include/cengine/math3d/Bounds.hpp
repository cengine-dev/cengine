#pragma once

#include <array>
#include <span>

#include <cengine/math3d/Math.hpp>

namespace cengine::math3d {

/// Uma esfera em volta de alguma coisa. Raio negativo: vazia. Raio infinito: nao se sabe o tamanho, e
/// ela toca em tudo. **EXPERIMENTAL**, como o resto deste arquivo.
struct Sphere
{
    Vec3  center = {};
    float radius = -1.0f;
};

/// Uma esfera com todos os pontos dentro. Nao e a menor que ha, mas nunca deixa um de fora.
[[nodiscard]] Sphere enclosing(std::span<const Vec3> points);
/// Uma esfera com as outras dentro. As vazias nao contam.
[[nodiscard]] Sphere enclosing(std::span<const Sphere> spheres);

/// A esfera levada pela matriz. Com escala desigual vale a maior: continua envolvendo tudo.
[[nodiscard]] Sphere transformed(const Mat4& matrix, const Sphere& sphere);

/// O que uma camera enxerga: o lado de dentro de seis planos.
struct Frustum
{
    /// `dot(normal, p) + offset` e a distancia ate o plano, positiva do lado de dentro.
    struct Plane
    {
        Vec3  normal = {};
        float offset = 0.0f;
    };
    /// Esquerda, direita, baixo, cima, perto e longe.
    std::array<Plane, 6> planes = {};
};

/// Os planos de uma `projecao * vista`, com a profundidade de 0 a 1. Serve a perspectiva e a
/// ortografica.
[[nodiscard]] Frustum frustumOf(const Mat4& viewProj);

/// Sem o plano de perto. E a conta de uma **sombra**: o que esta entre a luz e o lugar que ela cobre
/// faz sombra nele, por mais longe que esteja.
[[nodiscard]] Frustum openTowardViewer(Frustum frustum);

/// A esfera aparece, nem que seja em parte? Pode dizer que sim por engano, perto de um canto. Nunca diz
/// que nao de quem aparece.
[[nodiscard]] bool touches(const Frustum& frustum, const Sphere& sphere);

} // namespace cengine::math3d
