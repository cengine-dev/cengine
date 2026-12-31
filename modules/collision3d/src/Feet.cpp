#include <cengine/collision3d/Feet.hpp>

#include <cengine/collision3d/Raycast.hpp>

#include <algorithm>
#include <cmath>

namespace cengine::collision3d {

namespace {

constexpr Vec3 kUp = { 0.0f, 1.0f, 0.0f };

/// O plano em que o pe apoia: a altura dele na coluna do tornozelo.
struct Ground
{
    float height = 0.0f;
    Vec3  normal = kUp;
    bool  found = false;
};

/// Quanto o plano sobe ao andar `d` no chao.
float rise(const Vec3& normal, const Vec3& d) { return -(normal.x * d.x + normal.z * d.z) / normal.y; }

/// As quatro quinas da sola e o tornozelo procuram chao. O plano tem a inclinacao media, e passa por cima de todos.
Ground under(const Vec3& ankle, const Vec3& forward, const float floor, const Solids& solids, const FeetSettings& s)
{
    const float             flattest = std::cos(s.maxSlope);
    const Vec3              aside = cross(kUp, forward) * s.half;
    const Vec3              toe = forward * s.toe, heel = forward * -s.heel;
    const std::array<Vec3, 5> sole = { Vec3{}, toe + aside, toe - aside, heel + aside, heel - aside };
    std::array<Vec3, 5>     points = {};
    Vec3                    sum = {};
    std::size_t             count = 0;
    for (const Vec3& corner: sole)
    {
        const Vec3 from = Vec3{ ankle.x, floor + s.up, ankle.z } + corner;
        const auto hit = raycast(Ray{ from, -kUp, s.up + s.down }, solids);
        // Zero: o raio nasceu dentro, e ali e parede.
        if (hit && hit->distance > 0.0f && hit->normal.y >= flattest)
        {
            points[count++] = hit->point;
            sum = sum + hit->normal;
        }
    }
    if (count == 0)
    {
        return { floor };
    }
    Ground g{ -1e30f, normalized(sum), true };
    for (std::size_t i = 0; i < count; ++i)
    {
        g.height = std::max(g.height, points[i].y + rise(g.normal, ankle - points[i]));
    }
    return g;
}

/// De pe a prumo ate `normal`, que nunca aponta para baixo.
math3d::Quat leaning(const Vec3& normal)
{
    const Vec3 axis = cross(kUp, normal);
    return math3d::fromAxisAngle(axis, std::atan2(length(axis), normal.y));
}

} // namespace

FeetSettings scaled(FeetSettings s, const float times)
{
    for (float* const size: { &s.toe, &s.heel, &s.half, &s.up, &s.down })
    {
        *size *= times;
    }
    return s;
}

Feet::Pose Feet::plant(const std::span<const Leg> legs, const Vec3& forward, const float floor, const Solids& solids, const float dt,
                       const FeetSettings& s, const bool standing)
{
    Pose              pose;
    const float       wanted = standing ? 1.0f : 0.0f;
    m_hold = m_known ? wanted + (m_hold - wanted) * std::exp(-s.settle * std::max(dt, 0.0f)) : wanted;
    m_hold = std::fabs(m_hold - wanted) < 1e-3f ? wanted : m_hold;
    const Vec3        ahead = normalized(Vec3{ forward.x, 0.0f, forward.z });
    const std::size_t count = std::min(legs.size(), kMost);
    const float       left = std::exp(-s.sharpness * std::max(dt, 0.0f));

    for (std::size_t i = 0; i < count; ++i)
    {
        const Leg&   leg = legs[i];
        const Ground g = under(leg.ankle, ahead, floor, solids, s);
        Memory&      m = m_feet[i];
        if (!m_known)
        {
            m = { .shown = g.normal };
        }
        else
        {
            // O chao mudou porque o pe andou na ladeira, ou porque ela se move com o corpo? O que sobrar e salto.
            const Vec3  moved = leg.ankle - m.at;
            const float walked = g.height - m.ground - 0.5f * (rise(m.normal, moved) + rise(g.normal, moved));
            const float carried = walked - (floor - m_floor);
            m.lag = (m.lag - (std::fabs(walked) < std::fabs(carried) ? walked : carried)) * left;
            m.shown = normalized(g.normal + (m.shown - g.normal) * left);
        }
        m.at = leg.ankle;
        m.ground = g.height;
        m.normal = g.normal;

        // A altura que o pe tem na animacao vale na perpendicular da rampa, ou a sola entraria nela.
        const float high = std::max(0.0f, leg.ankle.y - floor);
        const float lift = g.height + m.lag - floor + high * (1.0f / m.shown.y - 1.0f);
        pose.feet[i] = { leg.ankle + kUp * (lift * m_hold), leaning(kUp + (m.shown - kUp) * m_hold), g.found };

        // O corpo desce so ate esta perna alcancar. Ela pode esticar o que ja esticava na animacao.
        const Vec3  reach = leg.ankle - leg.hip;
        const float longest = std::max(length(reach), 0.985f * leg.length);
        const float tall = std::sqrt(std::max(0.0f, longest * longest - reach.x * reach.x - reach.z * reach.z));
        pose.drop = std::min(pose.drop, pose.feet[i].ankle.y + tall - leg.hip.y);
    }
    pose.drop = pose.drop > -1e-4f ? 0.0f : std::max(pose.drop, -(s.down + s.up)); // arredondamento nao e descida
    if (m_known)
    {
        const float rate = pose.drop < m_drop ? s.lower : s.raise;
        pose.drop += (m_drop - pose.drop) * std::exp(-rate * std::max(dt, 0.0f));
    }
    m_drop = pose.drop > -1e-4f ? 0.0f : pose.drop;
    pose.drop = m_drop;
    m_floor = floor;
    m_known = true;
    return pose;
}

} // namespace cengine::collision3d
