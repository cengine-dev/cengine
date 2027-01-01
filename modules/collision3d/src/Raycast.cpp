#include <cengine/collision3d/Raycast.hpp>

#include "Nearest.hpp"
#include "Turned.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace cengine::collision3d {
namespace {

using namespace math3d;

/// Onde um raio de direcao UNITARIA entra na esfera, se ela estiver a frente.
/// Supoe a origem fora dela.
std::optional<float> enterSphere(const Vec3& origin, const Vec3& dir, const Vec3& center, const float radius)
{
    const Vec3  m = origin - center;
    const float b = dot(m, dir);
    // A distancia do centro a reta, e nao `b*b - c`: com a origem longe, aqueles
    // dois numeros enormes quase se anulam e a precisao vai junto.
    const Vec3  off = m - dir * b;
    const float inside = radius * radius - dot(off, off);
    if (b > 0.0f || inside < 0.0f)
    {
        return std::nullopt;
    }
    return std::max(0.0f, -b - std::sqrt(inside));
}

RayHit hitInside(const Ray& ray, const Vec3& dir) { return { 0.0f, ray.origin, -dir }; }

Vec3 closestOnAxis(const Capsule& c, const Vec3& p)
{
    const Vec3  axis = c.b - c.a;
    const float len2 = dot(axis, axis);
    return len2 > 0.0f ? c.a + axis * std::clamp(dot(p - c.a, axis) / len2, 0.0f, 1.0f) : c.a;
}

} // namespace

std::optional<RayHit> raycast(const Ray& ray, const Capsule& capsule)
{
    const Vec3 dir = normalized(ray.direction);
    if (dot(dir, dir) == 0.0f || ray.maxDistance < 0.0f)
    {
        return std::nullopt;
    }
    const Vec3 start = ray.origin - closestOnAxis(capsule, ray.origin);
    if (dot(start, start) <= capsule.radius * capsule.radius)
    {
        return hitInside(ray, dir);
    }

    // A capsula e um cilindro sem tampas mais duas esferas: a entrada e a
    // primeira das tres.
    std::optional<float> nearest = enterSphere(ray.origin, dir, capsule.a, capsule.radius);
    const auto           keepNearest = [&nearest](const std::optional<float> t) {
        if (t && (!nearest || *t < *nearest))
        {
            nearest = t;
        }
    };
    keepNearest(enterSphere(ray.origin, dir, capsule.b, capsule.radius));

    const Vec3  axis = capsule.b - capsule.a;
    const float height = length(axis);
    if (height > 0.0f)
    {
        // Visto ao longo do eixo, o cilindro e um circulo.
        const Vec3  up = axis * (1.0f / height);
        const Vec3  m = ray.origin - capsule.a;
        const Vec3  flatDir = dir - up * dot(dir, up);
        const Vec3  flatOrigin = m - up * dot(m, up);
        const float speed = length(flatDir);
        if (speed > 1e-6f)
        {
            if (const auto flat = enterSphere(flatOrigin, flatDir * (1.0f / speed), {}, capsule.radius))
            {
                const float t = *flat / speed;
                const float along = dot(m + dir * t, up);
                if (along >= 0.0f && along <= height)
                {
                    keepNearest(t);
                }
            }
        }
    }

    if (!nearest || *nearest > ray.maxDistance)
    {
        return std::nullopt;
    }
    const Vec3 point = ray.origin + dir * *nearest;
    return RayHit{ *nearest, point, normalized(point - closestOnAxis(capsule, point)) };
}

std::optional<RayHit> raycast(const Ray& ray, const Aabb& box)
{
    const Vec3 dir = normalized(ray.direction);
    if (dot(dir, dir) == 0.0f || ray.maxDistance < 0.0f)
    {
        return std::nullopt;
    }
    const std::array<float, 3> origin = { ray.origin.x, ray.origin.y, ray.origin.z };
    const std::array<float, 3> d = { dir.x, dir.y, dir.z };
    const std::array<float, 3> low = { box.min.x, box.min.y, box.min.z };
    const std::array<float, 3> high = { box.max.x, box.max.y, box.max.z };

    // Cada eixo da o trecho do raio que passa entre as duas faces; o acerto e
    // onde os tres trechos coincidem.
    float enter = 0.0f;
    float leave = ray.maxDistance;
    int   face = -1; // -1 = ja nasceu dentro
    for (int i = 0; i < 3; ++i)
    {
        if (d[i] == 0.0f)
        {
            if (origin[i] < low[i] || origin[i] > high[i])
            {
                return std::nullopt;
            }
            continue;
        }
        float t0 = (low[i] - origin[i]) / d[i];
        float t1 = (high[i] - origin[i]) / d[i];
        if (t0 > t1)
        {
            std::swap(t0, t1);
        }
        if (t0 > enter)
        {
            enter = t0;
            face = i;
        }
        leave = std::min(leave, t1);
        if (enter > leave)
        {
            return std::nullopt;
        }
    }
    if (face < 0)
    {
        // Encostado por fora e olhando para dentro tambem cai aqui: encostar conta.
        return hitInside(ray, dir);
    }
    std::array<float, 3> n = {};
    n[face] = d[face] > 0.0f ? -1.0f : 1.0f;
    return RayHit{ enter, ray.origin + dir * enter, { n[0], n[1], n[2] } };
}

std::optional<RayHit> raycast(const Ray& ray, const Obb& box)
{
    const Inside inside(box);
    return inside.out(raycast(inside.ray(ray), inside.box()));
}

std::optional<RayHit> raycast(const Ray& ray, const Solids& solids)
{
    return nearestOf(ray, 0.0f, solids, [](const Ray& r, const auto& box) { return raycast(r, box); });
}

} // namespace cengine::collision3d
