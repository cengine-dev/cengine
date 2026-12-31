#include <cengine/math3d/Limb.hpp>

#include <algorithm>
#include <cmath>

namespace cengine::math3d {

namespace {

constexpr float kTiny = 1e-6f;

/// `v` sem a parte que segue `axis`, que e unitario. Zero se so sobrou arredondamento.
Vec3 across(const Vec3& v, const Vec3& axis)
{
    const Vec3 r = v - axis * dot(v, axis);
    return length(r) > 1e-3f * length(v) ? normalized(r) : Vec3{};
}

/// Um lado qualquer, perpendicular ao eixo.
Vec3 anySide(const Vec3& axis)
{
    return normalized(cross(axis, std::fabs(axis.y) < 0.9f ? Vec3{ 0.0f, 1.0f, 0.0f } : Vec3{ 1.0f, 0.0f, 0.0f }));
}

/// O menor giro que leva uma direcao unitaria a outra. Opostas, passa por `side`.
Quat between(const Vec3& from, const Vec3& to, const Vec3& side)
{
    const Vec3  axis = cross(from, to);
    const float cosine = dot(from, to);
    if (length(axis) <= kTiny)
    {
        return cosine > 0.0f ? Quat{} : fromAxisAngle(cross(from, side), std::acos(-1.0f));
    }
    return fromAxisAngle(axis, std::atan2(length(axis), cosine));
}

} // namespace

LimbBend bend(const Vec3& root, const Vec3& mid, const Vec3& end, const Vec3& target, const Vec3& toward)
{
    LimbBend    r{ .mid = mid, .end = end };
    const float upper = length(mid - root);
    const float lower = length(end - mid);
    if (upper <= kTiny || lower <= kTiny)
    {
        return r;
    }

    // Um alvo em cima da raiz nao tem direcao: vale a de agora.
    const Vec3  asked = target - root;
    const float distance = length(asked);
    Vec3        axis = normalized(distance > kTiny ? asked : end - root);
    if (dot(axis, axis) == 0.0f)
    {
        axis = normalized(mid - root);
    }
    const float reach = std::clamp(distance, std::fabs(upper - lower), upper + lower);

    Vec3 side = across(toward, axis);
    if (dot(side, side) == 0.0f)
    {
        side = across(mid - root, axis);
    }
    if (dot(side, side) == 0.0f)
    {
        side = anySide(axis);
    }

    // A dobra: quanto ela avanca no eixo, e quanto sai dele.
    const float along = reach > kTiny ? (reach * reach + upper * upper - lower * lower) / (2.0f * reach) : 0.0f;
    const float out = std::sqrt(std::max(0.0f, upper * upper - along * along));
    r.mid = root + axis * along + side * out;
    r.end = root + axis * reach;
    r.reached = std::fabs(reach - distance) <= 1e-4f * (upper + lower);

    r.upper = between(normalized(mid - root), normalized(r.mid - root), side);
    r.lower = between(rotate(r.upper, normalized(end - mid)), normalized(r.end - r.mid), side);
    return r;
}

} // namespace cengine::math3d
