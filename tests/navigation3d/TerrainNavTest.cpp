#include <cengine/navigation3d/NavMap.hpp>

#include <cengine/collision3d/Contact.hpp>
#include <cengine/collision3d/Terrain.hpp>
#include <cengine/collision3d/Walk.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <random>
#include <vector>

// O mapa num morro. No terreno aberto ele nao anda para saber: a regua e o corpo, que anda.

namespace {

using namespace cengine::navigation3d;
using namespace cengine::collision3d;
using namespace cengine::math3d;

constexpr Walker kBody = {};

struct Place
{
    std::vector<float> heights;
    int                points;
    float              cell;
    float              side;
    std::vector<Aabb>  boxes;
    std::vector<Obb>   turned;

    Place(const float side_, const float cell_, const std::function<float(float, float)>& height)
        : points(static_cast<int>(std::lround(side_ / cell_)) + 1), cell(cell_), side(side_)
    {
        for (int j = 0; j < points; ++j)
        {
            for (int i = 0; i < points; ++i)
            {
                heights.push_back(height(static_cast<float>(i) * cell - side / 2, static_cast<float>(j) * cell - side / 2));
            }
        }
    }
    [[nodiscard]] Solids solids() const { return { boxes, turned, { heights, points, points, cell, { -side / 2, 0.0f, -side / 2 } } }; }
};

float flat(const Vec3& a, const Vec3& b) { return std::hypot(a.x - b.x, a.z - b.z); }

struct Step
{
    Vec3 body;
    bool grounded;
};

Step stepTo(const Vec3& body, const Vec3& goal, const Place& place)
{
    const float left = flat(body, goal);
    const Vec3  way = Vec3{ goal.x - body.x, 0.0f, goal.z - body.z } * (std::min(0.06f, left) / std::max(left, 1e-6f));
    const Walk  w = walk(standing(body, kBody.height, kBody.radius), way - Vec3{ 0.0f, 0.05f, 0.0f }, 1.0f, place.solids(),
                         kBody.stepHeight, kBody.maxSlope);
    return { body + w.displacement, w.grounded };
}

float hills(const float x, const float z) { return 1.5f * std::sin(x * 0.35f) * std::cos(z * 0.3f) + 0.5f * std::sin(x * 0.9f + z * 0.5f); }

} // namespace

TEST(TerrainNavTest, NoMorroAbertoTudoSeLiga)
{
    const Place  place(12.0f, 1.0f, hills);
    const NavMap map{ place.solids(), kBody };
    ASSERT_FALSE(map.spots().empty());
    EXPECT_EQ(map.islands(), 1u);
    for (const Spot& s: map.spots())
    {
        // Onde o mapa diz que se fica em pe, o corpo fica.
        const Walk w = walk(standing(s.position, kBody.height, kBody.radius), { 0.0f, -0.02f, 0.0f }, 1.0f, place.solids(), kBody.stepHeight);
        ASSERT_TRUE(w.grounded);
        ASSERT_LT(length(w.displacement), 1e-3f);
    }
    const Path path = map.path({ -5.0f, *heightAt(place.solids().terrain, -5.0f, -5.0f), -5.0f }, { 5.0f, *heightAt(place.solids().terrain, 5.0f, 5.0f), 5.0f });
    EXPECT_TRUE(path.reaches);
    EXPECT_EQ(path.points.size(), 1u); // nada no caminho: em linha reta, morro acima e abaixo
}

TEST(TerrainNavTest, OPisoEnterradoSoContaForaDoTerreno)
{
    Place place(8.0f, 1.0f, [](const float x, const float z) { return 0.6f * std::sin(x) * std::cos(z); });
    place.boxes = { { { -3.0f, -3.0f, -3.0f }, { 3.0f, -2.9f, 3.0f } } };
    const NavMap com(place.solids(), kBody);
    place.boxes.clear();
    const NavMap sem(place.solids(), kBody);
    ASSERT_EQ(com.spots().size(), sem.spots().size());
    for (std::size_t i = 0; i < com.spots().size(); ++i)
    {
        ASSERT_EQ(length(com.spots()[i].position - sem.spots()[i].position), 0.0f) << i;
        ASSERT_EQ(com.spots()[i].neighbours, sem.spots()[i].neighbours) << i;
    }

    place.boxes = { { { -8.0f, -3.0f, -8.0f }, { 8.0f, -2.9f, 8.0f } } }; // passa dele: ali se pisa no piso
    const NavMap largo(place.solids(), kBody);
    const auto   fora = largo.nearest({ 6.0f, -2.9f, 0.0f });
    ASSERT_NE(fora, NavMap::kNone);
    EXPECT_NEAR(largo.spots()[fora].position.y, -2.9f, 1e-3f);
    EXPECT_NE(largo.spots()[fora].neighbours, (decltype(largo.spots()[fora].neighbours){}));
}

TEST(TerrainNavTest, OParedaoSeContorna)
{
    // Um degrau de 2 m atravessa o lugar, menos de um lado, onde ha uma ladeira.
    const Place place(16.0f, 1.0f, [](const float x, const float z) { return x > 4.0f ? std::clamp(z * 0.5f + 1.0f, 0.0f, 2.0f) : z > 0.5f ? 2.0f : 0.0f; });
    const NavMap map{ place.solids(), kBody };
    const Vec3   low = { -5.0f, 0.0f, -4.0f };
    const Vec3   high = { -5.0f, 2.0f, 4.0f };
    const Path   path = map.path(low, high);
    ASSERT_TRUE(path.reaches);
    float farthest = -9.0f;
    for (const Vec3& p: path.points)
    {
        farthest = std::max(farthest, p.x);
    }
    EXPECT_GT(farthest, 3.5f);
    // Ao pe dele, encostado, tambem ha lugar.
    EXPECT_NE(map.nearest({ -5.0f, 0.0f, -0.45f }), NavMap::kNone);

    Vec3 body = low;
    for (const Vec3& p: path.points)
    {
        for (int n = 0; n < 400 && flat(body, p) > 0.05f; ++n)
        {
            body = stepTo(body, p, place).body;
        }
    }
    EXPECT_LT(flat(body, high), 0.06f);
    EXPECT_NEAR(body.y, 2.0f, 0.05f);
}

// Morros sorteados, com paredoes, blocos e tabuas. O que o mapa diz, o corpo faz, e onde o corpo
// vai, o mapa conhece.
TEST(TerrainNavTest, OMapaEOCorpoConcordam)
{
    std::mt19937 random(9);
    const auto   between = [&](const float a, const float b) { return std::uniform_real_distribution<float>(a, b)(random); };
    int          trips = 0;
    int          lost = 0;
    int          wandered = 0;
    int          unknown = 0;
    int          leaps = 0;
    for (int world = 0; world < 24; ++world)
    {
        const float cell = world % 3 == 0 ? 0.5f : world % 3 == 1 ? 1.0f : 2.0f;
        const float high = between(0.3f, 1.3f) * cell;
        Place       place(12.0f, cell, [&](float, float) { return between(0.0f, high); });
        for (int i = 0; i < 5 && world % 2; ++i)
        {
            const Vec3 at = { between(-5.0f, 3.0f), -1.0f, between(-5.0f, 3.0f) };
            place.boxes.push_back({ at, at + Vec3{ between(0.5f, 3.0f), between(1.2f, 2.8f), between(0.5f, 3.0f) } });
            place.turned.push_back({ { between(-4.0f, 4.0f), between(0.0f, 0.8f), between(-4.0f, 4.0f) },
                                     { between(0.6f, 1.5f), 0.15f, between(1.0f, 2.0f) },
                                     fromAxisAngle({ 0.0f, 1.0f, 0.0f }, between(0.0f, 6.0f)) * fromAxisAngle({ 1.0f, 0.0f, 0.0f }, between(0.0f, 0.7f)) });
        }
        const NavMap map{ place.solids(), kBody };
        ASSERT_FALSE(map.spots().empty()) << world;
        for (const Spot& s: map.spots())
        {
            const auto invades = [&](const auto& solid) {
                const auto touch = contact(standing(s.position, kBody.height, kBody.radius), solid);
                return touch && touch->depth > 5e-3f;
            };
            ASSERT_FALSE(std::ranges::any_of(place.boxes, invades) || std::ranges::any_of(place.turned, invades) || invades(place.solids().terrain))
                << world;
        }
        for (int i = 0; i < 40; ++i)
        {
            const Vec3 from = map.spots()[random() % map.spots().size()].position;
            const Vec3 to = map.spots()[random() % map.spots().size()].position;
            const Path plan = map.path(from, to);
            ASSERT_FALSE(plan.points.empty());
            if (!plan.reaches)
            {
                continue;
            }
            ++trips;
            Vec3 body = from;
            for (const Vec3& p: plan.points)
            {
                for (int n = 0; n < 400 && flat(body, p) > 0.05f; ++n)
                {
                    body = stepTo(body, p, place).body;
                }
            }
            lost += flat(body, to) > 0.05f || std::fabs(body.y - to.y) > 0.4f;
        }

        Vec3     body = map.spots()[random() % map.spots().size()].position;
        uint32_t island = map.spots()[map.nearest(body)].island;
        Vec3     heading = {};
        bool     fell = false;
        for (int i = 0; i < 2000; ++i)
        {
            if (i % 40 == 0)
            {
                const float angle = between(0.0f, 6.28f);
                heading = { std::cos(angle), 0.0f, std::sin(angle) };
            }
            const Step s = stepTo(body, body + heading, place);
            if (std::max(std::fabs(s.body.x), std::fabs(s.body.z)) > 5.9f)
            {
                heading = -heading; // a beirada do mundo
                continue;
            }
            body = s.body;
            fell = fell || !s.grounded;
            if (!s.grounded)
            {
                continue;
            }
            ++wandered;
            const uint32_t now = map.nearest(body);
            if (now == NavMap::kNone)
            {
                ++unknown;
                continue;
            }
            leaps += !fell && map.spots()[now].island != island;
            island = map.spots()[now].island;
            fell = false;
        }
    }
    EXPECT_GT(trips, 300);
    EXPECT_LE(lost, trips / 200) << "de " << trips;
    EXPECT_LE(unknown, wandered / 200) << "de " << wandered;
    EXPECT_LE(leaps, wandered / 500) << "de " << wandered;
}

TEST(TerrainNavTest, AoLongoDaFendaMaisEstreitaQueOCorpo)
{
    // Entre um muro e uma face ingreme sobra meio metro: o corpo anda apoiado nos dois, no ar.
    Place place(16.0f, 1.0f, [](const float x, const float z) { return std::fabs(x) <= 3.0f && z >= 1.0f ? 2.0f : 0.0f; });
    place.boxes.push_back({ { -3.0f, -1.0f, -1.5f }, { 3.0f, 3.0f, -0.5f } });
    const NavMap map{ place.solids(), kBody };
    Vec3         body = { -2.0f, 0.6f, -0.1f };
    for (int i = 0; i < 60; ++i)
    {
        body = stepTo(body, body, place).body;
    }
    ASSERT_GT(body.y, 0.1f); // encaixado
    EXPECT_NEAR(map.spots()[map.nearest(body)].position.y, body.y, 0.03f);
    const Vec3 to = body + Vec3{ 4.0f, 0.0f, 0.0f };
    const Path path = map.path(body, to);
    ASSERT_TRUE(path.reaches);
    for (const Vec3& p: path.points)
    {
        for (int n = 0; n < 400 && flat(body, p) > 0.05f; ++n)
        {
            body = stepTo(body, p, place).body;
        }
    }
    EXPECT_LT(flat(body, to), 0.06f);
}

TEST(TerrainNavTest, DeUmEncaixeQuaseSempreHaSaida)
{
    std::mt19937 random(1);
    const auto   between = [&](const float a, const float b) { return std::uniform_real_distribution<float>(a, b)(random); };
    int          wedges = 0;
    int          stuck = 0;
    for (int world = 0; world < 30; ++world)
    {
        Place place(12.0f, 1.0f, [&](float, float) { return between(0.0f, 1.2f); });
        for (int i = 0; i < 6; ++i)
        {
            const Vec3 at = { between(-5.0f, 3.0f), -1.0f, between(-5.0f, 3.0f) };
            place.boxes.push_back({ at, at + Vec3{ between(0.5f, 3.0f), between(1.8f, 3.5f), between(0.5f, 3.0f) } });
        }
        const NavMap map{ place.solids(), kBody };
        std::vector<int> size(map.islands());
        for (const Spot& s: map.spots())
        {
            ++size[s.island];
        }
        const auto largest = static_cast<uint32_t>(std::ranges::max_element(size) - size.begin());
        const Vec3 to = std::ranges::find(map.spots(), largest, &Spot::island)->position;
        for (const Spot& s: map.spots())
        {
            if (size[s.island] == 1)
            {
                ++wedges;
                stuck += !map.path(s.position, to).reaches;
            }
        }
    }
    EXPECT_GT(wedges, 300);
    EXPECT_LT(stuck, wedges / 5) << "de " << wedges; // sobra o topo dos blocos, de onde so se pula
}

TEST(TerrainNavTest, OPedacoRefeitoFicaIgualAoMapaDoZero)
{
    std::mt19937 random(3);
    const auto   between = [&](const float a, const float b) { return std::uniform_real_distribution<float>(a, b)(random); };
    Place        place(14.0f, 1.0f, [&](const float x, const float z) { return hills(x, z) + (x > 2.0f && z > 2.0f ? 1.5f : 0.0f); });
    NavMap       map{ place.solids(), kBody };
    for (int i = 0; i < 12; ++i)
    {
        Aabb where;
        if (i % 3 == 2)
        {
            where = place.boxes.front();
            place.boxes.erase(place.boxes.begin());
        }
        else
        {
            const Vec3 at = { between(-6.0f, 4.0f), between(-1.0f, 1.0f), between(-6.0f, 4.0f) };
            where = { at, at + Vec3{ between(0.3f, 2.5f), between(0.3f, 2.0f), between(0.3f, 2.5f) } };
            place.boxes.push_back(where);
        }
        map.refresh(place.solids(), where);
        const NavMap fresh{ place.solids(), kBody };
        ASSERT_EQ(map.spots().size(), fresh.spots().size()) << i;
        ASSERT_EQ(map.islands(), fresh.islands()) << i;
        for (std::size_t s = 0; s < fresh.spots().size(); ++s)
        {
            ASSERT_EQ(length(map.spots()[s].position - fresh.spots()[s].position), 0.0f) << i;
            ASSERT_EQ(map.spots()[s].neighbours, fresh.spots()[s].neighbours) << i;
        }
    }
}
