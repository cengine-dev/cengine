#include <cengine/math3d/Bounds.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

namespace cengine::math3d {
namespace {

/// Os planos saem de uma matriz de `float`, e uma casca destas cobre o arredondamento.
constexpr float kSlack = 1e-3f;

struct Box
{
    Vec3 min = { std::numeric_limits<float>::infinity(), std::numeric_limits<float>::infinity(), std::numeric_limits<float>::infinity() };
    Vec3 max = -min;

    void add(const Vec3& p, const float around = 0.0f)
    {
        min = { std::min(min.x, p.x - around), std::min(min.y, p.y - around), std::min(min.z, p.z - around) };
        max = { std::max(max.x, p.x + around), std::max(max.y, p.y + around), std::max(max.z, p.z + around) };
    }
    [[nodiscard]] Vec3 middle() const { return (min + max) * 0.5f; }
};

} // namespace

Sphere enclosing(const std::span<const Vec3> points)
{
    if (points.empty())
    {
        return {};
    }
    Box box;
    for (const Vec3& p: points)
    {
        box.add(p);
    }
    Sphere all{ box.middle(), 0.0f };
    for (const Vec3& p: points)
    {
        all.radius = std::max(all.radius, length(p - all.center));
    }
    return all;
}

Sphere enclosing(const std::span<const Sphere> spheres)
{
    Box  box;
    bool some = false;
    for (const Sphere& s: spheres)
    {
        if (s.radius < 0.0f)
        {
            continue;
        }
        if (!std::isfinite(s.radius))
        {
            return s;
        }
        box.add(s.center, s.radius);
        some = true;
    }
    if (!some)
    {
        return {};
    }
    Sphere all{ box.middle(), 0.0f };
    for (const Sphere& s: spheres)
    {
        if (s.radius >= 0.0f)
        {
            all.radius = std::max(all.radius, length(s.center - all.center) + s.radius);
        }
    }
    return all;
}

Sphere transformed(const Mat4& matrix, const Sphere& sphere)
{
    const float* m = matrix.m;
    const Vec3   x = { m[0], m[1], m[2] };
    const Vec3   y = { m[4], m[5], m[6] };
    const Vec3   z = { m[8], m[9], m[10] };
    const Vec3   c = x * sphere.center.x + y * sphere.center.y + z * sphere.center.z + Vec3{ m[12], m[13], m[14] };
    if (sphere.radius < 0.0f || !std::isfinite(sphere.radius))
    {
        return { c, sphere.radius };
    }
    // O maior esticao da matriz ao quadrado nao passa da maior soma de uma linha de `transposta * matriz`.
    // Sem cisalhamento os produtos cruzados sao zero, e sobra a maior escala.
    const float xy = std::fabs(dot(x, y));
    const float yz = std::fabs(dot(y, z));
    const float zx = std::fabs(dot(z, x));
    const float most = std::max({ dot(x, x) + xy + zx, dot(y, y) + xy + yz, dot(z, z) + yz + zx });
    return { c, sphere.radius * std::sqrt(most) };
}

Frustum frustumOf(const Mat4& viewProj)
{
    const float* m = viewProj.m;
    Frustum      f;
    for (int i = 0; i < 6; ++i)
    {
        // Dentro: -w <= x <= w, -w <= y <= w, 0 <= z <= w.
        const int   axis = i / 2;
        const float sign = i % 2 == 0 ? 1.0f : -1.0f;
        const float w = i == 4 ? 0.0f : 1.0f;
        float       p[4] = {};
        for (int k = 0; k < 4; ++k)
        {
            p[k] = w * m[k * 4 + 3] + sign * m[k * 4 + axis];
        }
        const Vec3  normal = { p[0], p[1], p[2] };
        const float size = length(normal);
        // Um plano sem direcao nao separa nada: fica zerado, e tudo esta dentro.
        f.planes[static_cast<std::size_t>(i)] = size > 0.0f ? Frustum::Plane{ normal * (1.0f / size), p[3] / size + kSlack } : Frustum::Plane{};
    }
    return f;
}

Frustum openTowardViewer(Frustum frustum)
{
    frustum.planes[4] = {};
    return frustum;
}

bool touches(const Frustum& frustum, const Sphere& sphere)
{
    if (sphere.radius < 0.0f)
    {
        return false;
    }
    return std::none_of(frustum.planes.begin(), frustum.planes.end(),
                        [&sphere](const Frustum::Plane& p) { return dot(p.normal, sphere.center) + p.offset < -sphere.radius; });
}

} // namespace cengine::math3d
