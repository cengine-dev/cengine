#include <cengine/collision3d/Sweep.hpp>

#include "Nearest.hpp"
#include "Turned.hpp"

#include <algorithm>
#include <array>

// Uma esfera contra uma forma e um PONTO contra a forma engordada pelo raio dela.

namespace cengine::collision3d {

using namespace math3d;

std::optional<RayHit> sweep(const Ray& path, const float radius, const Capsule& capsule)
{
    if (radius <= 0.0f)
    {
        return raycast(path, capsule);
    }
    auto hit = raycast(path, Capsule{ capsule.a, capsule.b, capsule.radius + radius });
    if (hit && hit->distance > 0.0f)
    {
        hit->point = hit->point - hit->normal * radius;
    }
    return hit;
}

std::optional<RayHit> sweep(const Ray& path, const float radius, const Aabb& box)
{
    if (radius <= 0.0f)
    {
        return raycast(path, box);
    }
    const Vec3 r = { radius, radius, radius };
    if (!raycast(path, Aabb{ box.min - r, box.max + r }))
    {
        return std::nullopt; // a maioria sai aqui
    }

    // A caixa engordada tem quinas REDONDAS: sao tres caixas, cada uma esticada
    // num eixo so, e uma capsula em cada uma das doze arestas. A entrada e a
    // primeira de todas. Engordar a caixa por igual pararia a esfera no ar, perto
    // de uma quina que ela nao toca.
    std::optional<RayHit> nearest;
    for (const Vec3& grow: { Vec3{ radius, 0.0f, 0.0f }, Vec3{ 0.0f, radius, 0.0f }, Vec3{ 0.0f, 0.0f, radius } })
    {
        keepNearest(nearest, raycast(path, Aabb{ box.min - grow, box.max + grow }));
    }
    const std::array<float, 2> xs = { box.min.x, box.max.x };
    const std::array<float, 2> ys = { box.min.y, box.max.y };
    const std::array<float, 2> zs = { box.min.z, box.max.z };
    for (const int i: { 0, 1 })
    {
        for (const int j: { 0, 1 })
        {
            keepNearest(nearest, raycast(path, Capsule{ { xs[0], ys[i], zs[j] }, { xs[1], ys[i], zs[j] }, radius }));
            keepNearest(nearest, raycast(path, Capsule{ { xs[i], ys[0], zs[j] }, { xs[i], ys[1], zs[j] }, radius }));
            keepNearest(nearest, raycast(path, Capsule{ { xs[i], ys[j], zs[0] }, { xs[i], ys[j], zs[1] }, radius }));
        }
    }
    if (!nearest || nearest->distance <= 0.0f)
    {
        return nearest;
    }

    // A normal sai de onde a esfera parou, e nao da peca que respondeu: na emenda
    // entre duas pecas o arredondamento escolhe qualquer uma.
    const Vec3 center = nearest->point;
    nearest->point = { std::clamp(center.x, box.min.x, box.max.x), std::clamp(center.y, box.min.y, box.max.y),
                       std::clamp(center.z, box.min.z, box.max.z) };
    const Vec3 out = normalized(center - nearest->point);
    if (dot(out, out) > 0.0f)
    {
        nearest->normal = out;
    }
    return nearest;
}

std::optional<RayHit> sweep(const Ray& path, const float radius, const Obb& box)
{
    const Inside inside(box);
    return inside.out(sweep(inside.ray(path), radius, inside.box()));
}

std::optional<RayHit> sweep(const Ray& path, const float radius, const Solids& solids)
{
    return nearestOf(path, std::max(radius, 0.0f), solids, [radius](const Ray& r, const auto& box) { return sweep(r, radius, box); });
}

} // namespace cengine::collision3d
