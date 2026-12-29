#pragma once

#include <cengine/collision3d/Raycast.hpp>

// Interno: visto de dentro, um bloco girado e uma caixa reta no meio do mundo. As contas sao
// feitas la, e a resposta volta girada.

namespace cengine::collision3d {

class Inside
{
public:
    explicit Inside(const Obb& box) : m_box(box), m_back{ -box.rotation.x, -box.rotation.y, -box.rotation.z, box.rotation.w } {}

    [[nodiscard]] Aabb    box() const { return { -m_box.half, m_box.half }; }
    [[nodiscard]] Vec3    point(const Vec3& p) const { return rotate(m_back, p - m_box.center); }
    [[nodiscard]] Capsule capsule(const Capsule& c) const { return { point(c.a), point(c.b), c.radius }; }
    [[nodiscard]] Ray     ray(const Ray& r) const { return { point(r.origin), rotate(m_back, r.direction), r.maxDistance }; }

    [[nodiscard]] Vec3 directionOut(const Vec3& d) const { return rotate(m_box.rotation, d); }

    [[nodiscard]] std::optional<RayHit> out(std::optional<RayHit> hit) const
    {
        if (hit)
        {
            hit->point = m_box.center + directionOut(hit->point);
            hit->normal = directionOut(hit->normal);
        }
        return hit;
    }

private:
    const Obb&   m_box;
    math3d::Quat m_back;
};

} // namespace cengine::collision3d
