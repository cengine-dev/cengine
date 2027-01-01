#include <cengine/navigation3d/Surround.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <numeric>
#include <optional>

namespace cengine::navigation3d {

namespace {

constexpr float kWhole = 2.0f * std::numbers::pi_v<float>;
constexpr int   kLooks = 4; ///< em quantos pedacos se olha a volta ate o lugar que se quer

/// Um na roda: quem e, e de que lado do alvo esta.
struct Around
{
    std::size_t body = 0;
    float       bearing = 0.0f;
};

float flat(const Vec3& a, const Vec3& b) { return std::hypot(a.x - b.x, a.z - b.z); }

/// O ponto da roda naquele lado, ou nada se o chao acaba antes.
std::optional<Vec3> place(const NavMap& map, const Vec3& target, const float bearing, const float distance)
{
    const Vec3 wanted = target + Vec3{ std::sin(bearing), 0.0f, std::cos(bearing) } * distance;
    const auto found = map.straight(target, wanted);
    return found && flat(*found, target) > distance * 0.75f ? found : std::nullopt;
}

/// Um grupo na mesma roda. `ring` vem em ordem de lado.
void spread(const NavMap& map, const Vec3& target, const std::span<const Around> ring, const float distance,
            const SurroundSettings& s, std::vector<Vec3>& goals)
{
    const std::size_t n = ring.size();
    for (std::size_t i = 0; i < n; ++i)
    {
        // Quanto ha ate o vizinho de cada lado. Sozinho, os dois sao ele mesmo, e ele fica onde esta.
        const float here = ring[i].bearing;
        const float after = i + 1 < n ? ring[i + 1].bearing - here : ring[0].bearing + kWhole - here;
        const float before = i > 0 ? here - ring[i - 1].bearing : here + kWhole - ring[n - 1].bearing;
        const float turn = std::clamp((after - before) * 0.5f, -s.turn, s.turn);

        // Ate onde da para ir por ali. Uma parede no meio da volta e o fim dela.
        auto best = place(map, target, here, distance);
        for (int k = 1; k <= kLooks; ++k)
        {
            const auto next = place(map, target, here + turn * static_cast<float>(k) / kLooks, distance);
            if (!next && best)
            {
                break;
            }
            best = next ? next : best;
        }
        if (best)
        {
            goals[ring[i].body] = *best;
        }
    }
}

} // namespace

std::vector<Vec3> surround(const NavMap& map, const Vec3& target, const std::span<const Vec3> bodies,
                           const SurroundSettings& settings)
{
    std::vector<Vec3> goals(bodies.size(), target);
    if (map.nearest(target) == NavMap::kNone || !(settings.distance > 0.0f) || !(settings.gap > 0.0f))
    {
        return goals;
    }

    // Os mais perto ficam na primeira roda. Quem ja esta nela e mais perto que quem espera, e por isso fica.
    std::vector<std::size_t> order(bodies.size());
    std::iota(order.begin(), order.end(), std::size_t{ 0 });
    std::ranges::stable_sort(order, {}, [&](const std::size_t i) { return flat(bodies[i], target); });

    float               distance = settings.distance;
    std::vector<Around> ring;
    for (std::size_t first = 0; first < order.size(); distance += settings.gap)
    {
        const auto fit = std::max<std::size_t>(1, static_cast<std::size_t>(kWhole * distance / settings.gap));
        const auto end = std::min(order.size(), first + fit);
        ring.clear();
        for (; first < end; ++first)
        {
            const Vec3 from = bodies[order[first]] - target;
            ring.push_back({ order[first], std::atan2(from.x, from.z) });
        }
        std::ranges::stable_sort(ring, {}, &Around::bearing);
        spread(map, target, ring, distance, settings, goals);
    }
    return goals;
}

} // namespace cengine::navigation3d
