#include <cengine/collision3d/Slide.hpp>

#include "Nearby.hpp"
#include "PushOut.hpp"

#include <algorithm>
#include <cmath>
#include <optional>

namespace cengine::collision3d {
namespace {

using namespace math3d;

/// 25 mil raios de caminho. Acima disso para antes, em vez de travar o quadro.
constexpr float kMaxSteps = 100000.0f;

Capsule moved(const Capsule& c, const Vec3& by) { return { c.a + by, c.b + by, c.radius }; }

std::optional<Contact> deepest(const Capsule& capsule, const Solids& solids)
{
    std::optional<Contact> worst;
    const auto             keep = [&](const auto& solid) {
        const auto c = contact(capsule, solid);
        if (c && (!worst || c->depth > worst->depth))
        {
            worst = c;
        }
    };
    std::ranges::for_each(solids.boxes, keep);
    std::ranges::for_each(solids.turned, keep);
    if (!solids.terrain.empty())
    {
        keep(solids.terrain);
    }
    return worst;
}

/// Empurra `offset` para fora das caixas. False se nao coube.
bool pushOut(const Capsule& capsule, Vec3& offset, Nearby& nearby)
{
    // Visto de cima, a capsula cabe num circulo em volta do meio dela.
    const Vec3  middle = (capsule.a + capsule.b) * 0.5f;
    const float reach = std::hypot(capsule.b.x - capsule.a.x, capsule.b.z - capsule.a.z) * 0.5f + capsule.radius;
    return pushUntilFree(offset, capsule.radius * 1e-3f, [&](const Vec3& at) {
        return deepest(moved(capsule, at), nearby.at(middle.x + at.x, middle.z + at.z, reach));
    });
}

} // namespace

Vec3 slide(const Capsule& capsule, const Vec3& displacement, const Solids& solids)
{
    const float distance = length(displacement);
    if (!(capsule.radius > 0.0f) || !std::isfinite(distance))
    {
        return {};
    }

    Nearby nearby(solids, std::min(distance, 4.0f) + capsule.radius);
    Vec3   offset = {};
    pushOut(capsule, offset, nearby);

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
        if (!pushOut(capsule, next, nearby) || length(next - offset) > capsule.radius * 0.5f)
        {
            break; // nao cabe: fica no ultimo lugar bom
        }
        offset = next;
    }
    return offset;
}

} // namespace cengine::collision3d
