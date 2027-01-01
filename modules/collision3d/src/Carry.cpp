#include <cengine/collision3d/Carry.hpp>

#include <cengine/collision3d/Walk.hpp>

#include <cengine/collision3d/Contact.hpp>

#include "Nearby.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace cengine::collision3d {
namespace {

using namespace math3d;

Capsule moved(const Capsule& c, const Vec3& by) { return { c.a + by, c.b + by, c.radius }; }
Aabb    moved(const Aabb& b, const Vec3& by) { return { b.min + by, b.max + by }; }
Obb     moved(const Obb& b, const Vec3& by) { return { b.center + by, b.half, b.rotation }; }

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

/// Um lado de alguma coisa: o corpo tem de andar ao menos `least` na direcao de `out`.
struct Side
{
    Vec3  out;
    float least;
};

/// O menor passo que sai de todos os lados ao mesmo tempo, ou nada se nao ha. Empurrar de um em um
/// ficaria indo e vindo entre uma porta e um muro torto.
template <std::size_t Most>
class WayOut
{
public:
    [[nodiscard]] bool full() const { return m_count == Most; }
    void               add(const Side& side) { m_sides[m_count++] = side; }

    /// O menor passo sai encostando em um, dois ou tres dos lados: experimenta todos.
    [[nodiscard]] std::optional<Vec3> shortest(const float slack) const
    {
        std::optional<Vec3> best;
        const auto          consider = [&](const Vec3& way) {
            const auto clears = [&](const Side& s) { return dot(s.out, way) >= s.least - slack; };
            if ((!best || dot(way, way) < dot(*best, *best)) && std::all_of(m_sides.begin(), end(), clears))
            {
                best = way;
            }
        };
        consider({});
        for (std::size_t i = 0; i < m_count; ++i)
        {
            const Side& a = m_sides[i];
            consider(a.out * a.least);
            for (std::size_t j = i + 1; j < m_count; ++j)
            {
                const Side& b = m_sides[j];
                const Vec3  edge = cross(a.out, b.out); // por onde os dois se cruzam
                const float wide = dot(edge, edge);
                if (wide < kFlat)
                {
                    continue; // paralelos
                }
                const Vec3 onBoth = (cross(b.out, edge) * a.least + cross(edge, a.out) * b.least) * (1.0f / wide);
                consider(onBoth);
                for (std::size_t k = j + 1; k < m_count; ++k)
                {
                    const Side& c = m_sides[k];
                    if (const float along = dot(c.out, edge); along * along > kFlat)
                    {
                        consider(onBoth + edge * ((c.least - dot(c.out, onBoth)) / along));
                    }
                }
            }
        }
        return best;
    }

private:
    static constexpr float kFlat = 1e-6f;

    [[nodiscard]] auto end() const { return m_sides.begin() + static_cast<std::ptrdiff_t>(m_count); }

    std::array<Side, Most> m_sides = {};
    std::size_t            m_count = 0;
};

/// O corpo entre o que anda e o que e parado.
struct Crowd
{
    const Capsule&         body;
    const Solids&          solids;
    std::span<const Mover> movers;
    Nearby&                nearby;

    /// O que esta em volta do corpo, levado de `offset`.
    [[nodiscard]] const Solids& around(const Vec3& offset) const
    {
        const float wide = std::hypot(body.b.x - body.a.x, body.b.z - body.a.z) * 0.5f;
        return nearby.at((body.a.x + body.b.x) * 0.5f + offset.x, (body.a.z + body.b.z) * 0.5f + offset.z, wide + body.radius * 1.01f);
    }

    [[nodiscard]] bool exists(const Mover& m) const
    {
        return m.box < (m.turned ? solids.turned.size() : solids.boxes.size()) && std::isfinite(length(m.by));
    }

    [[nodiscard]] bool still(const std::size_t i, const bool turned) const
    {
        return std::ranges::none_of(movers, [&](const Mover& m) { return m.box == i && m.turned == turned; });
    }

    struct Touch
    {
        Contact                    how;
        std::optional<std::size_t> mover; ///< nenhum: e coisa parada
    };

    /// O que o corpo, levado de `offset`, tem mais fundo dentro dele quando os blocos ja andaram
    /// `part` do passo, de 0 a 1.
    [[nodiscard]] std::optional<Touch> deepest(const Vec3& offset, const float part) const
    {
        const Capsule        at = moved(body, offset);
        std::optional<Touch> worst;
        const auto           look = [&](const auto& box, const std::optional<std::size_t> mover) {
            const auto c = contact(at, box);
            if (c && (!worst || c->depth > worst->how.depth))
            {
                worst = Touch{ *c, mover };
            }
        };
        const auto parked = [&](const auto& boxes, const bool turned) {
            for (std::size_t i = 0; i < boxes.size(); ++i)
            {
                if (still(turned ? nearby.turned(i) : nearby.straight(i), turned))
                {
                    look(boxes[i], std::nullopt);
                }
            }
        };
        const Solids& close = around(offset);
        parked(close.boxes, false);
        parked(close.turned, true);
        if (!solids.terrain.empty())
        {
            look(solids.terrain, std::nullopt);
        }
        for (std::size_t m = 0; m < movers.size(); ++m)
        {
            const Mover& mover = movers[m];
            if (!exists(mover))
            {
                continue;
            }
            if (mover.turned)
            {
                look(moved(solids.turned[mover.box], mover.by * part), m);
            }
            else
            {
                look(moved(solids.boxes[mover.box], mover.by * part), m);
            }
        }
        return worst;
    }

    /// Tira `offset` de dentro de tudo. False se nao ha para onde ir, e `by` e quem aperta.
    [[nodiscard]] bool free(Vec3& offset, const float part, std::optional<std::size_t>& by) const
    {
        const float tolerance = body.radius * 1e-3f;
        const Vec3  from = offset;
        WayOut<12>  way;
        float       pushing = 0.0f;
        by.reset();
        for (;;)
        {
            const auto touch = deepest(offset, part);
            if (!touch || touch->how.depth <= tolerance)
            {
                return true;
            }
            const Vec3& out = touch->how.normal;
            // A culpa e de quem vem para cima do corpo, e nao de quem esta parado ou se afasta.
            if (const float push = touch->mover ? dot(movers[*touch->mover].by, out) : 0.0f; push > pushing)
            {
                pushing = push;
                by = touch->mover;
            }
            if (way.full())
            {
                return false;
            }
            way.add({ out, dot(out, offset - from) + touch->how.depth });
            const auto step = way.shortest(tolerance * 0.25f);
            // Mais que meio raio de uma vez e escapar por uma fresta que quase nao abre.
            if (!step || length(*step) > body.radius * 0.5f)
            {
                return false;
            }
            offset = from + *step;
        }
    }

    /// O bloco passa perto do corpo neste passo?
    [[nodiscard]] bool near(const Mover& m, const float reach) const
    {
        const Capsule fat{ body.a, body.b, body.radius + reach };
        return m.turned ? contact(fat, solids.turned[m.box]).has_value() : contact(fat, solids.boxes[m.box]).has_value();
    }
};

} // namespace

Ride carry(const Capsule& capsule, const Solids& solids, const std::span<const Mover> movers, const float maxSlope)
{
    if (!(capsule.radius > 0.0f))
    {
        return {};
    }
    Nearby      nearby(solids, capsule.radius);
    const Crowd crowd{ capsule, solids, movers, nearby };
    const auto  hold = [&](const std::size_t i, const bool turned, const float rise) -> std::optional<Hold> {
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
        if (!crowd.exists(mover))
        {
            continue;
        }
        if (const auto h = hold(mover.box, mover.turned, mover.by.y); h && (!best || h->beats(*best)))
        {
            best = h;
            ride.on = m;
        }
    }
    const auto heldByStill = [&](const bool turned) {
        const Solids& close = crowd.around({});
        for (std::size_t near = 0; near < (turned ? close.turned.size() : close.boxes.size()); ++near)
        {
            const std::size_t i = turned ? nearby.turned(near) : nearby.straight(near);
            if (const auto h = crowd.still(i, turned) ? hold(i, turned, 0.0f) : std::nullopt; h && h->beats(*best))
            {
                return true;
            }
        }
        return false;
    };
    const auto heldByGround = [&] {
        const Solids alone{ std::span<const Aabb>{}, {}, solids.terrain };
        const auto   h = solids.terrain.empty() ? std::nullopt : holds(capsule, solids.terrain, alone, 0.0f, maxSlope);
        return h && h->beats(*best);
    };
    if (best && (heldByStill(false) || heldByStill(true) || heldByGround()))
    {
        ride.on.reset();
    }

    const Vec3 taken = ride.on ? movers[*ride.on].by : Vec3{};
    const float going = length(taken);
    float       farthest = going;
    bool        touched = ride.on.has_value();
    for (const Mover& m: movers)
    {
        if (crowd.exists(m) && crowd.near(m, length(m.by) + going))
        {
            touched = true;
            farthest = std::max(farthest, length(m.by));
        }
    }
    if (!touched)
    {
        return ride;
    }

    // Passos curtos: um bloco nunca entra tanto no corpo que a saida mais curta seja a do outro lado.
    constexpr float kMostSteps = 100000.0f; // como no `slide`
    const float     steps = std::clamp(std::ceil(farthest / (capsule.radius * 0.125f)), 1.0f, kMostSteps);
    for (float i = 1.0f; i <= steps; ++i)
    {
        std::optional<std::size_t> by;
        const float                part = i / steps;
        if (Vec3 next = ride.displacement + taken * (1.0f / steps); crowd.free(next, part, by))
        {
            ride.displacement = next;
            continue;
        }
        // Se nao da para ir junto, uma parede segura e o chao passa por baixo.
        Vec3 stays = ride.displacement;
        if (!crowd.free(stays, part, by) && by)
        {
            ride.squeezedBy = by;
            break;
        }
        ride.displacement = stays;
    }
    return ride;
}

std::vector<Ride> carryOrStop(const std::span<const Capsule> capsules, const Solids& solids, const std::span<Mover> movers,
                              const float maxSlope)
{
    std::vector<Ride> rides;
    rides.reserve(capsules.size());
    // Quem para pode mudar a resposta dos que ja responderam: recomeca. A culpa e sempre de um que
    // anda, e por isso acaba: a cada volta ha um a menos.
    while (rides.size() < capsules.size())
    {
        const Ride& ride = rides.emplace_back(carry(capsules[rides.size()], solids, movers, maxSlope));
        if (ride.squeezedBy)
        {
            movers[*ride.squeezedBy].by = {};
            rides.clear();
        }
    }
    return rides;
}

} // namespace cengine::collision3d
