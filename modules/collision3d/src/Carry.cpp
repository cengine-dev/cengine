#include <cengine/collision3d/Carry.hpp>

#include <cengine/collision3d/Walk.hpp>

#include "SlideAmong.hpp"

#include <algorithm>
#include <cmath>

namespace cengine::collision3d {
namespace {

using namespace math3d;

/// Quanto um solido segura o corpo.
struct Hold
{
    float rise;  ///< quanto ele sobe neste passo: os pes ficam no que terminar mais alto
    float under; ///< 1 bem embaixo do centro, e menos para a beirada

    [[nodiscard]] bool beats(const Hold& other) const
    {
        constexpr float kSame = 1e-5f;
        return std::fabs(rise - other.rise) > kSame ? rise > other.rise : under > other.under + kSame;
    }
};

/// Segura mesmo quem responde e o `walk`, so com aquele solido no mundo.
template <class Box>
std::optional<Hold> holds(const Capsule& body, const Box& box, const Solids& alone, const float rise, const float maxSlope)
{
    // Na beirada a ponta redonda passa acima da quina, e nao a toca: ate 0,134 do raio.
    const auto c = contact(moved(body, { 0.0f, body.radius * -0.15f, 0.0f }), box);
    if (!c || c->normal.y <= 0.0f || !walk(body, {}, 0.0f, alone, 0.0f, maxSlope).grounded)
    {
        return std::nullopt;
    }
    return Hold{ rise, c->normal.y };
}

} // namespace

Ride carry(const Capsule& capsule, const Solids& solids, const std::span<const Mover> movers, const float maxSlope)
{
    const auto hold = [&](const std::size_t i, const bool turned, const float rise) -> std::optional<Hold> {
        if (turned)
        {
            const Solids alone{ std::span<const Aabb>{}, solids.turned.subspan(i, 1) };
            return holds(capsule, solids.turned[i], alone, rise, maxSlope);
        }
        return holds(capsule, solids.boxes[i], solids.boxes.subspan(i, 1), rise, maxSlope);
    };

    Ride                ride;
    std::optional<Hold> best;
    for (std::size_t m = 0; m < movers.size(); ++m)
    {
        const Mover& mover = movers[m];
        if (mover.box >= (mover.turned ? solids.turned.size() : solids.boxes.size()) || !std::isfinite(length(mover.by)))
        {
            continue;
        }
        if (const auto h = hold(mover.box, mover.turned, mover.by.y); h && (!best || h->beats(*best)))
        {
            best = h;
            ride.on = m;
        }
    }
    if (!best)
    {
        return {};
    }

    const auto still = [&](const std::size_t i, const bool turned) {
        return std::ranges::none_of(movers, [&](const Mover& m) { return m.box == i && m.turned == turned; });
    };
    const auto heldByStill = [&](const std::size_t count, const bool turned) {
        for (std::size_t i = 0; i < count; ++i)
        {
            if (const auto h = still(i, turned) ? hold(i, turned, 0.0f) : std::nullopt; h && h->beats(*best))
            {
                return true;
            }
        }
        return false;
    };
    if (heldByStill(solids.boxes.size(), false) || heldByStill(solids.turned.size(), true))
    {
        return {};
    }
    ride.displacement = slideAmong(capsule, movers[*ride.on].by, solids, still);
    return ride;
}

} // namespace cengine::collision3d
