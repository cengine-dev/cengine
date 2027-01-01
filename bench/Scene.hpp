#pragma once

#include <cengine/collision3d/Shapes.hpp>

#include <cmath>
#include <random>
#include <vector>

// O lugar em que se mede: blocos espalhados num chao, sempre com a mesma densidade. Com mais blocos o
// lugar cresce, e o que esta em volta de cada corpo continua igual. Assim, o que encarece ao
// passar de cem para dez mil e so o que se paga pelo que esta longe.

namespace bench {

using namespace cengine::collision3d;
using namespace cengine::math3d;

struct Scene
{
    std::vector<Aabb> boxes;  ///< o primeiro e o chao
    std::vector<Obb>  turned; ///< um em cada cinco blocos
    float             half = 0.0f; ///< metade do lado do chao

    [[nodiscard]] Solids solids() const { return { boxes, turned }; }
};

inline float between(std::mt19937& dice, const float low, const float high)
{
    return low + (high - low) * static_cast<float>(dice() >> 8) * 0x1p-24f;
}

inline Scene scatter(const int count)
{
    std::mt19937 dice(7);
    Scene        scene;
    scene.half = std::sqrt(static_cast<float>(count)) * 1.5f + 2.0f; // um bloco a cada 9 m2
    scene.boxes.push_back({ { -scene.half, -1.0f, -scene.half }, { scene.half, 0.0f, scene.half } });
    for (int i = 0; i < count; ++i)
    {
        const Vec3 half = { between(dice, 0.25f, 0.9f), between(dice, 0.1f, 1.5f), between(dice, 0.25f, 0.9f) };
        const Vec3 at = { between(dice, -scene.half, scene.half), half.y, between(dice, -scene.half, scene.half) };
        if (i % 5 == 4)
        {
            const float a = between(dice, 0.0f, 3.0f);
            scene.turned.push_back({ at, half, { 0.0f, std::sin(a), 0.0f, std::cos(a) } });
        }
        else
        {
            scene.boxes.push_back({ at - half, at + half });
        }
    }
    return scene;
}

} // namespace bench
