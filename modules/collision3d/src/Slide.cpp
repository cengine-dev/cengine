#include <cengine/collision3d/Slide.hpp>

#include <cengine/collision3d/Contact.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

namespace cengine::collision3d {
namespace {

using namespace math3d;

/// Quinas pedem mais de um empurrao: sair de uma parede pode entrar em outra.
constexpr int kMaxPushes = 8;

/// 25 mil raios de caminho. Acima disso para antes, em vez de travar o quadro.
constexpr float kMaxSteps = 100000.0f;

Capsule moved(const Capsule& c, const Vec3& by) { return { c.a + by, c.b + by, c.radius }; }

std::optional<Contact> deepest(const Capsule& capsule, const std::span<const Aabb> solids)
{
    std::optional<Contact> worst;
    for (const Aabb& box: solids)
    {
        const auto c = contact(capsule, box);
        if (c && (!worst || c->depth > worst->depth))
        {
            worst = c;
        }
    }
    return worst;
}

/// Empurra `offset` para fora das caixas. False se nao coube.
bool pushOut(const Capsule& capsule, Vec3& offset, const std::span<const Aabb> solids)
{
    const float tolerance = capsule.radius * 1e-3f;
    for (int i = 0; i < kMaxPushes; ++i)
    {
        const auto c = deepest(moved(capsule, offset), solids);
        if (!c || c->depth <= tolerance)
        {
            return true;
        }
        offset = offset + c->normal * c->depth;
    }
    const auto left = deepest(moved(capsule, offset), solids);
    return !left || left->depth <= tolerance;
}

} // namespace

Vec3 slide(const Capsule& capsule, const Vec3& displacement, const std::span<const Aabb> solids)
{
    const float distance = length(displacement);
    if (!(capsule.radius > 0.0f) || !std::isfinite(distance))
    {
        return {};
    }

    Vec3 offset = {};
    pushOut(capsule, offset, solids);

    // Passo de um quarto do raio, e resultado a menos de meio raio de onde
    // estava: o eixo da capsula, que comeca a um raio de qualquer parede, nao tem
    // como chegar ao outro lado dela.
    const float maxStep = capsule.radius * 0.25f;
    const float wanted = std::max(1.0f, std::ceil(distance / maxStep));
    const Vec3  step = displacement * (1.0f / wanted);
    const int   steps = static_cast<int>(std::min(wanted, kMaxSteps));
    for (int i = 0; i < steps; ++i)
    {
        Vec3 next = offset + step;
        if (!pushOut(capsule, next, solids) || length(next - offset) > capsule.radius * 0.5f)
        {
            break; // nao cabe: fica no ultimo lugar bom
        }
        offset = next;
    }
    return offset;
}

} // namespace cengine::collision3d
