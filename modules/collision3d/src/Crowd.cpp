#include <cengine/collision3d/Crowd.hpp>

#include <cengine/collision3d/Raycast.hpp>
#include <cengine/collision3d/Walk.hpp>

#include <algorithm>
#include <cmath>
#include <numeric>
#include <vector>

namespace cengine::collision3d {

namespace {

constexpr float kSlip = 0.2f;     ///< o maior encontro que se desfaz de uma vez, entre quem esta em alturas diferentes
constexpr float kSteepest = 0.7f; ///< a altura da normal de onde ainda se fica em pe: 45 graus

Vec3 flat(const Vec3& v) { return { v.x, 0.0f, v.z }; }

bool hasFloor(const Crowded& c, const Vec3& feet, const Solids& solids)
{
    const float reach = std::max(c.stepHeight, 0.1f);
    const auto  floor = raycast(Ray{ feet + Vec3{ 0.0f, reach, 0.0f }, { 0.0f, -1.0f, 0.0f }, 2.0f * reach }, solids);
    return floor && floor->normal.y > kSteepest;
}

void push(Crowded& c, const Vec3& by, const Solids& solids)
{
    if (dot(by, by) == 0.0f)
    {
        return;
    }
    const Vec3 there = c.feet + walk(standing(c.feet, c.height, c.radius), by, 1.0f, solids, c.stepHeight).displacement;
    if (hasFloor(c, there, solids) || !hasFloor(c, c.feet, solids)) // quem ja esta no ar cai de qualquer jeito
    {
        c.feet = there;
    }
}

void part(Crowded& a, Crowded& b, const std::size_t pair, const Solids& solids, const float firmness)
{
    const float together = a.radius + b.radius;
    const Vec3  between = flat(a.feet - b.feet);
    const float d = length(between);
    const float yield = a.gives + b.gives;
    if (d >= together || yield <= 0.0f || a.feet.y >= b.feet.y + b.height || b.feet.y >= a.feet.y + a.height)
    {
        return;
    }
    // No mesmo ponto nao ha lado: cada par sai para um, ou um monte deles faria fila.
    const float turn = 2.4f * static_cast<float>(pair);
    const Vec3  away = d > 1e-3f ? between * (1.0f / d) : Vec3{ std::cos(turn), 0.0f, std::sin(turn) };

    const Vec3  goingA = flat(a.going), goingB = flat(b.going);
    const float speeds = length(goingA) * length(goingB);
    const bool  crossing = speeds > 0.0f && dot(goingA, goingB) < 0.5f * speeds;
    const Vec3  aside = crossing ? Vec3{ away.z, 0.0f, -away.x } : Vec3{};

    // Quem cai em cima de outro ja chega no meio dele: escorrega para o lado, e nao salta.
    const bool  onTop = std::fabs(a.feet.y - b.feet.y) > std::max(a.stepHeight, b.stepHeight);
    const float deep = onTop ? std::min(together - d, kSlip) : together - d;
    const Vec3  step = (away + aside) * (deep * firmness / yield);
    push(a, step * a.gives, solids);
    push(b, step * -b.gives, solids);
}

} // namespace

void separate(const std::span<Crowded> bodies, const Solids& solids, const float firmness)
{
    // Em ordem de X, so se olha quem vem logo a seguir.
    std::vector<std::size_t> order(bodies.size());
    std::iota(order.begin(), order.end(), std::size_t{ 0 });
    std::ranges::stable_sort(order, {}, [&](const std::size_t i) { return bodies[i].feet.x; });
    std::vector<float> x(bodies.size());
    std::ranges::transform(order, x.begin(), [&](const std::size_t i) { return bodies[i].feet.x; });

    float widest = 0.0f;
    for (const Crowded& c: bodies)
    {
        widest = std::max(widest, c.radius);
    }
    for (std::size_t i = 0; i < order.size(); ++i)
    {
        Crowded& a = bodies[order[i]];
        for (std::size_t j = i + 1; j < order.size() && x[j] - x[i] < a.radius + widest; ++j)
        {
            part(a, bodies[order[j]], i + j, solids, firmness);
        }
    }
}

} // namespace cengine::collision3d
