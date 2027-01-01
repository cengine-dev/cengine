#include <gtest/gtest.h>

#include <cengine/collision3d/Carry.hpp>
#include <cengine/collision3d/Index.hpp>
#include <cengine/collision3d/Raycast.hpp>
#include <cengine/collision3d/Slide.hpp>
#include <cengine/collision3d/Sweep.hpp>
#include <cengine/collision3d/Walk.hpp>

#include <algorithm>
#include <bit>
#include <cmath>
#include <random>
#include <vector>

using namespace cengine::collision3d;
using namespace cengine::math3d;

namespace {

/// Um lugar sorteado: blocos retos e girados de todo tamanho, encostados e uns dentro dos outros, e um morro.
struct Place
{
    std::vector<Aabb>  boxes;
    std::vector<Obb>   turned;
    std::vector<float> heights;
    Terrain            hill;
    std::mt19937       dice;
    float              half = 0.0f;

    Place(const unsigned seed, const int count, const bool withHill, const Vec3& center = {}) : dice(seed)
    {
        half = std::sqrt(static_cast<float>(count)) * 1.2f + 2.0f;
        boxes.push_back({ center + Vec3{ -half, -1.0f, -half }, center + Vec3{ half, 0.0f, half } });
        for (int i = 0; i < count; ++i)
        {
            // Em numeros redondos eles se encostam e empatam, que e onde a ordem importa.
            const auto round = [&](const float v) { return i % 3 == 0 ? std::round(v * 2.0f) * 0.5f : v; };
            const Vec3 size = { round(between(0.5f, 2.0f)), round(between(0.5f, 3.0f)), round(between(0.5f, 2.0f)) };
            const Vec3 at = center + Vec3{ round(between(-half, half)), round(between(-0.5f, 2.0f)), round(between(-half, half)) };
            if (i % 4 == 3)
            {
                turned.push_back({ at, size * 0.5f, fromAxisAngle({ between(-1.0f, 1.0f), between(-1.0f, 1.0f), 1.0f }, between(0.0f, 1.0f)) });
            }
            else
            {
                boxes.push_back({ at - size * 0.5f, at + size * 0.5f });
            }
        }
        if (withHill)
        {
            hill = { {}, 12, 12, half / 6.0f, center + Vec3{ -half, 0.2f, -half } };
            for (int i = 0; i < 144; ++i)
            {
                heights.push_back(between(0.0f, 1.2f));
            }
            hill.heights = heights;
        }
    }

    float between(const float low, const float high) { return low + (high - low) * static_cast<float>(dice() >> 8) * 0x1p-24f; }
    Vec3  spot(const Vec3& center, const float low, const float high)
    {
        return center + Vec3{ between(-half, half), between(low, high), between(-half, half) };
    }

    [[nodiscard]] Solids all(const Index* index = nullptr) const { return { boxes, turned, hill, index }; }
};

bool same(const float a, const float b) { return std::bit_cast<std::uint32_t>(a) == std::bit_cast<std::uint32_t>(b); }
bool same(const Vec3& a, const Vec3& b) { return same(a.x, b.x) && same(a.y, b.y) && same(a.z, b.z); }
bool same(const std::optional<RayHit>& a, const std::optional<RayHit>& b)
{
    return a.has_value() == b.has_value() && (!a || (same(a->distance, b->distance) && same(a->point, b->point) && same(a->normal, b->normal)));
}
bool same(const Walk& a, const Walk& b)
{
    return same(a.displacement, b.displacement) && same(a.verticalVelocity, b.verticalVelocity) && a.grounded == b.grounded &&
           same(a.stepped, b.stepped);
}

} // namespace

/// Longe da origem a conta arredonda mais: os dois lugares tem de servir.
class IndexTest : public testing::TestWithParam<std::tuple<int, bool, float>>
{
protected:
    [[nodiscard]] Vec3 center() const { return { std::get<2>(GetParam()), 0.0f, -std::get<2>(GetParam()) }; }
    [[nodiscard]] Place place(const unsigned seed) const { return { seed, std::get<0>(GetParam()), std::get<1>(GetParam()), center() }; }
};

TEST_P(IndexTest, RaiosETirosRespondemIgual)
{
    int hits = 0;
    for (unsigned seed = 0; seed < 8; ++seed)
    {
        Place       p = place(seed);
        const Index index(p.all());
        for (int i = 0; i < 500; ++i)
        {
            Vec3 direction = { p.between(-1.0f, 1.0f), p.between(-0.6f, 0.4f), p.between(-1.0f, 1.0f) };
            if (i % 4 == 0) // rente aos eixos, que e onde se divide por zero
            {
                direction = { i % 8 == 0 ? 1.0f : 0.0f, i % 8 == 4 && i % 3 == 0 ? -1.0f : 0.0f, i % 8 == 4 && i % 3 != 0 ? 1.0f : 0.0f };
            }
            Vec3 from = p.spot(center(), -0.5f, 4.0f);
            if (i % 5 == 0) // em cima da face de um bloco
            {
                from = p.boxes[p.dice() % p.boxes.size()].max;
            }
            const float far = i % 3 == 0 ? std::numeric_limits<float>::infinity() : p.between(0.1f, 20.0f);
            const Ray   ray = { from, direction, far };
            const auto  plain = raycast(ray, p.all());
            ASSERT_TRUE(same(plain, raycast(ray, p.all(&index)))) << "raio " << i << " do lugar " << seed;
            const float radius = p.between(0.02f, 0.5f);
            ASSERT_TRUE(same(sweep(ray, radius, p.all()), sweep(ray, radius, p.all(&index)))) << "tiro " << i << " do lugar " << seed;
            hits += plain.has_value();
        }
    }
    EXPECT_GT(hits, 400); // senao a comparacao seria entre nadas
}

TEST_P(IndexTest, AndarDeslizarESerLevadoRespondemIgual)
{
    int walked = 0;
    for (unsigned seed = 0; seed < 8; ++seed)
    {
        Place       p = place(seed + 50);
        const Index index(p.all());
        for (int i = 0; i < 12; ++i)
        {
            Vec3        at = p.spot(center(), 1.0f, 4.0f);
            float       fall = 0.0f;
            const float radius = i % 4 == 3 ? 0.9f : 0.4f;
            for (int s = 0; s < 60; ++s)
            {
                const float dt = s % 20 == 19 ? 0.5f : 1.0f / 60.0f; // um quadro preso anda metros de uma vez
                fall -= 20.0f * dt;
                const Vec3    v = { p.between(-5.0f, 5.0f), s % 17 == 0 ? 4.0f : std::max(fall, -12.0f), p.between(-5.0f, 5.0f) };
                const Capsule body = standing(at, 1.8f, radius);
                const Walk    plain = walk(body, v, dt, p.all(), 0.35f);
                ASSERT_TRUE(same(plain, walk(body, v, dt, p.all(&index), 0.35f))) << "passo " << s << " do corpo " << i << " do lugar " << seed;
                ASSERT_TRUE(same(slide(body, v * dt, p.all()), slide(body, v * dt, p.all(&index))));

                const Mover movers[] = { { .box = p.dice() % p.boxes.size(), .by = { 0.05f, 0.05f, 0.0f } },
                                         { .box = p.dice() % p.turned.size(), .by = { 0.0f, 0.1f, 0.05f }, .turned = true },
                                         { .box = 0, .by = { 0.0f, 0.02f, 0.03f } } };
                const Ride  a = carry(body, p.all(), movers);
                const Ride  b = carry(body, p.all(&index), movers);
                ASSERT_TRUE(same(a.displacement, b.displacement) && a.on == b.on && a.squeezedBy == b.squeezedBy);

                at = at + plain.displacement;
                fall = plain.verticalVelocity;
                walked += length(Vec3{ plain.displacement.x, 0.0f, plain.displacement.z }) > 0.001f;
            }
        }
    }
    EXPECT_GT(walked, 1000);
}

TEST_P(IndexTest, UmBlocoQueMudaDeLugarContinuaSendoAchado)
{
    Place p = place(9);
    Index index(p.all());
    for (int i = 0; i < 400; ++i)
    {
        const bool turned = i % 2 == 1;
        const Vec3 by = { p.between(-6.0f, 6.0f), p.between(-0.5f, 0.5f), p.between(-6.0f, 6.0f) };
        const auto which = p.dice() % (turned ? p.turned.size() : p.boxes.size());
        if (turned)
        {
            p.turned[which].center = p.turned[which].center + by;
        }
        else
        {
            p.boxes[which] = { p.boxes[which].min + by, p.boxes[which].max + by };
        }
        index.update(p.all(), which, turned);
        const Ray ray = { p.spot(center(), 0.0f, 3.0f), { p.between(-1.0f, 1.0f), -0.1f, p.between(-1.0f, 1.0f) } };
        ASSERT_TRUE(same(raycast(ray, p.all()), raycast(ray, p.all(&index))));
        const Capsule body = standing(p.spot(center(), 0.0f, 2.0f), 1.8f, 0.4f);
        ASSERT_TRUE(same(walk(body, { 3.0f, -1.0f, 0.0f }, 0.1f, p.all(), 0.35f), walk(body, { 3.0f, -1.0f, 0.0f }, 0.1f, p.all(&index), 0.35f)));
    }
}

INSTANTIATE_TEST_SUITE_P(Lugares, IndexTest,
                         testing::Combine(testing::Values(4, 40, 400), testing::Bool(), testing::Values(0.0f, 3000.0f)));

TEST(Index, ComOutraContaDeBlocosEIgnorado)
{
    std::vector<Aabb> boxes = { { { -1.0f, 0.0f, -1.0f }, { 1.0f, 1.0f, 1.0f } } };
    const Index       index(boxes);
    boxes.push_back({ { 4.0f, 0.0f, -1.0f }, { 5.0f, 1.0f, 1.0f } });
    const Ray ray = { { 10.0f, 0.5f, 0.0f }, { -1.0f, 0.0f, 0.0f } };
    EXPECT_FLOAT_EQ(raycast(ray, Solids{ boxes, {}, {}, &index })->distance, 5.0f); // o bloco novo
}

TEST(Index, VazioNaoAcusaNada)
{
    const Index             index{ Solids{} };
    const std::vector<Aabb> none;
    EXPECT_FALSE(raycast({ {}, { 1.0f, 0.0f, 0.0f } }, Solids{ none, {}, {}, &index }));
    EXPECT_FALSE(walk(standing({}, 1.8f, 0.4f), { 0.0f, -1.0f, 0.0f }, 0.1f, Solids{ none, {}, {}, &index }).grounded);
}
