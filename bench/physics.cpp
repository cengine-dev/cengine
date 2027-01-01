#include <cengine/physics3d/World.hpp>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <vector>

// Quanto custa um passo com tantos corpos caindo num cercado, todos se tocando: o pior caso. Parados, eles dormem.

using namespace cengine::physics3d;
using Clock = std::chrono::steady_clock;

namespace {

constexpr float kDt = 1.0f / 60.0f;

double ms(const Clock::time_point from) { return std::chrono::duration<double, std::milli>(Clock::now() - from).count(); }

} // namespace

int main()
{
    std::vector<Aabb> place = { { { -50, -1, -50 }, { 50, 0, 50 } } };
    for (const float s: { -1.0f, 1.0f })
    {
        place.push_back({ { s * 6 - 0.25f, 0, -6 }, { s * 6 + 0.25f, 9, 6 } });
        place.push_back({ { -6, 0, s * 6 - 0.25f }, { 6, 9, s * 6 + 0.25f } });
    }
    for (const int count: { 100, 300, 1000, 2000 })
    {
        World world;
        for (int i = 0; i < count; ++i)
        {
            const Shape shape = i % 3 == 0 ? Shape::ball(0.25f) : Shape::box({ 0.3f, 0.25f, 0.35f });
            world.add({ .shape = shape,
                        .position = { static_cast<float>(i % 11) - 5.0f + 0.01f * static_cast<float>(i % 7),
                                      1.0f + static_cast<float>(i / 121) * 0.8f, static_cast<float>(i / 11 % 11) - 5.0f } });
        }
        double worst = 0.0;
        double sum = 0.0;
        int    steps = 0;
        for (int i = 0; i < 240; ++i)
        {
            const bool all = world.awake() == world.size();
            const auto from = Clock::now();
            world.step(kDt, place);
            const double took = ms(from);
            worst = std::max(worst, took);
            sum += all ? took : 0.0;
            steps += all ? 1 : 0;
        }
        for (int i = 0; i < 1200 && world.awake() > 0; ++i)
        {
            world.step(kDt, place);
        }
        const auto from = Clock::now();
        for (int i = 0; i < 100; ++i)
        {
            world.step(kDt, place);
        }
        std::printf("%5d corpos: %7.3f ms por passo, pior %7.3f; dormindo %7.4f\n", count, sum / std::max(steps, 1), worst, ms(from) / 100.0);
    }
}
