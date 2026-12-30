#pragma once

#include <cengine/collision3d/Contact.hpp>

#include "PushOut.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>

// De dentro do modulo: o `slide`, com a escolha do que conta como solido.

namespace cengine::collision3d {

inline Capsule moved(const Capsule& c, const Vec3& by) { return { c.a + by, c.b + by, c.radius }; }

/// `counts(i, turned)`: este solido segura?
template <class Counts>
std::optional<Contact> deepestAmong(const Capsule& capsule, const Solids& solids, const Counts& counts)
{
    std::optional<Contact> worst;
    const auto             look = [&](const auto& boxes, const bool turned) {
        for (std::size_t i = 0; i < boxes.size(); ++i)
        {
            if (!counts(i, turned))
            {
                continue;
            }
            const auto c = contact(capsule, boxes[i]);
            if (c && (!worst || c->depth > worst->depth))
            {
                worst = c;
            }
        }
    };
    look(solids.boxes, false);
    look(solids.turned, true);
    return worst;
}

template <class Counts>
Vec3 slideAmong(const Capsule& capsule, const Vec3& displacement, const Solids& solids, const Counts& counts)
{
    /// 25 mil raios de caminho. Acima disso para antes, em vez de travar o quadro.
    constexpr float kMaxSteps = 100000.0f;

    const float distance = math3d::length(displacement);
    if (!(capsule.radius > 0.0f) || !std::isfinite(distance))
    {
        return {};
    }
    // Empurra `offset` para fora das caixas. False se nao coube.
    const auto pushOut = [&](Vec3& offset) {
        return pushUntilFree(offset, capsule.radius * 1e-3f,
                             [&](const Vec3& at) { return deepestAmong(moved(capsule, at), solids, counts); });
    };

    Vec3 offset = {};
    pushOut(offset);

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
        if (!pushOut(next) || math3d::length(next - offset) > capsule.radius * 0.5f)
        {
            break; // nao cabe: fica no ultimo lugar bom
        }
        offset = next;
    }
    return offset;
}

} // namespace cengine::collision3d
