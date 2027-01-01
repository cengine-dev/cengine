// cengine_bench: o preco de cada pergunta da collision3d, com 10 a 10.000 blocos no lugar.
//
//     cmake -S . -B out/bench -DCMAKE_BUILD_TYPE=Release -DCENGINE_BUILD_BENCH=ON -DCENGINE_BUILD_TESTS=OFF
//     cmake --build out/bench --target cengine_bench && out/bench/bench/cengine_bench
//
// O numero entre parenteses resume as respostas: mudou o preco e nao ele, ninguem perdeu nada.

#include "Ask.hpp"

#include <cengine/collision3d/Index.hpp>
#include <cengine/collision3d/Sweep.hpp>
#include <cengine/collision3d/Walk.hpp>

namespace {

using namespace bench;

void measure(const char* who, const int count, const Scene& scene, const Solids& solids)
{
    const int few = solids.index || count < 1000 ? 4000 : 400; // sem indice, demora
    double    check = 0.0;
    const auto cast = [&](const char* what, const std::vector<Ray>& all, const float radius) {
        const double ns = nanos(few, [&] {
            check = 0.0;
            for (const Ray& ray: all)
            {
                const auto hit = radius > 0.0f ? sweep(ray, radius, solids) : raycast(ray, solids);
                check += hit ? static_cast<double>(hit->distance) : 0.0;
            }
        });
        line(who, count, what, ns, check);
    };
    cast("raio de 30 m", rays(scene, few, 1.0f, false, 30.0f), 0.0f);
    cast("raio do pe, 0,8 m", rays(scene, few, 0.6f, true, 0.8f), 0.0f);
    cast("tiro, um passo", rays(scene, few, 1.0f, false, 0.27f), 0.1f);

    const int steps = few / kBodies;
    const double ns = nanos(steps * kBodies, [&] {
        Wander                                wander;
        std::vector<Vec3>                     at;
        std::vector<float>                    fall(kBodies);
        for (int i = 0; i < kBodies; ++i)
        {
            at.push_back(start(scene, i));
        }
        for (int s = 0; s < steps; ++s)
        {
            for (int i = 0; i < kBodies; ++i)
            {
                const auto b = static_cast<std::size_t>(i);
                const Vec3 way = wander.next(i, at[b], scene.half);
                fall[b] -= 20.0f * kDt;
                const Walk w = walk(standing(at[b], 1.8f, 0.4f), { way.x, fall[b], way.z }, kDt, solids, 0.35f);
                at[b] = at[b] + w.displacement;
                fall[b] = w.verticalVelocity;
            }
        }
        check = 0.0;
        for (const Vec3& p: at)
        {
            check += static_cast<double>(p.x + p.y + p.z);
        }
    });
    line(who, count, "um corpo anda um passo", ns, check);
}

} // namespace

int main()
{
    for (const int count: { 10, 100, 1000, 10000 })
    {
        const Scene scene = scatter(count);
        const Index index(scene.solids());
        measure("sem indice", count, scene, scene.solids());
        measure("com indice", count, scene, { scene.boxes, scene.turned, {}, &index });
        line("com indice", count, "montar", nanos(1, [&] { const Index again(scene.solids()); }), 0.0);
    }
}
