#pragma once

#include "Scene.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>

// O que se pergunta e como se mede. Fica separado de quem responde, para outra biblioteca poder responder ao mesmo.

namespace bench {

constexpr float kDt = 1.0f / 60.0f;
constexpr int   kBodies = 20;

/// O melhor de cinco, em nanossegundos por vez: o que atrapalha so atrasa, e nunca adianta.
template <class Run>
double nanos(const int times, Run&& run)
{
    double best = 1e30;
    for (int go = 0; go < 5; ++go)
    {
        const auto from = std::chrono::steady_clock::now();
        run();
        best = std::min(best, std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - from).count() / times);
    }
    return best;
}

inline std::vector<Ray> rays(const Scene& scene, const int count, const float high, const bool down, const float longest)
{
    std::mt19937     dice(3);
    std::vector<Ray> all;
    for (int i = 0; i < count; ++i)
    {
        const float a = between(dice, 0.0f, 6.28f);
        all.push_back({ { between(dice, -scene.half, scene.half), high, between(dice, -scene.half, scene.half) },
                        down ? Vec3{ 0.0f, -1.0f, 0.0f } : Vec3{ std::cos(a), 0.0f, std::sin(a) }, longest });
    }
    return all;
}

/// Para onde cada corpo anda: vira de vez em quando, e volta quando chega a beirada.
struct Wander
{
    std::mt19937      dice{ 11 };
    std::vector<Vec3> way = std::vector<Vec3>(kBodies);

    Vec3 next(const int body, const Vec3& at, const float half)
    {
        Vec3& w = way[static_cast<std::size_t>(body)];
        if (std::fabs(at.x) > half - 2.0f || std::fabs(at.z) > half - 2.0f)
        {
            w = normalized(Vec3{ -at.x, 0.0f, -at.z }) * 4.0f;
        }
        else if (dice() % 60 == 0 || dot(w, w) == 0.0f)
        {
            const float a = between(dice, 0.0f, 6.28f);
            w = Vec3{ std::cos(a), 0.0f, std::sin(a) } * 4.0f;
        }
        return w;
    }
};

inline Vec3 start(const Scene& scene, const int body)
{
    std::mt19937 dice(100 + static_cast<unsigned>(body));
    return { between(dice, -scene.half * 0.8f, scene.half * 0.8f), 3.5f, between(dice, -scene.half * 0.8f, scene.half * 0.8f) };
}

inline void line(const char* who, const int count, const char* what, const double ns, const double check)
{
    std::printf("%-10s %6d blocos  %-28s %10.2f us   (%.1f)\n", who, count, what, ns / 1000.0, check);
}

} // namespace bench
