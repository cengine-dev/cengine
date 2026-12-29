#include <cengine/navigation3d/NavMap.hpp>

#include <cengine/collision3d/Contact.hpp>
#include <cengine/collision3d/Walk.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

namespace {

using namespace cengine::navigation3d;
using namespace cengine::collision3d;
using namespace cengine::math3d;

constexpr Walker kBody = {};
constexpr Aabb   kFloor = { { -5.0f, -0.3f, -5.0f }, { 5.0f, 0.0f, 5.0f } };

/// Os dois pontos estao no mapa, e se vai andando de um ao outro?
bool joined(const NavMap& map, const Vec3& a, const Vec3& b)
{
    const uint32_t i = map.nearest(a);
    const uint32_t j = map.nearest(b);
    EXPECT_NE(i, NavMap::kNone) << a.x << "," << a.y << "," << a.z;
    EXPECT_NE(j, NavMap::kNone) << b.x << "," << b.y << "," << b.z;
    return i != NavMap::kNone && j != NavMap::kNone && map.spots()[i].island == map.spots()[j].island;
}

/// O patamar de 2 m no fundo, e a escada de 10 degraus.
std::vector<Aabb> withStairs()
{
    std::vector<Aabb> boxes = { kFloor, { { -5.0f, 0.0f, -5.0f }, { 5.0f, 2.0f, -3.0f } } };
    for (int i = 0; i < 9; ++i)
    {
        boxes.push_back({ { -1.0f, 0.0f, -3.0f }, { 1.0f, 0.2f * static_cast<float>(i + 1), 0.6f - 0.4f * static_cast<float>(i) } });
    }
    return boxes;
}

} // namespace

TEST(NavMapTest, NoChaoLisoTudoSeLiga)
{
    const std::vector<Aabb> boxes = { kFloor };
    const NavMap            map{ boxes, kBody };
    ASSERT_EQ(map.islands(), 1u);
    EXPECT_EQ(map.spots().size(), 52u * 52u); // ate meio raio para fora da beirada
    for (const Spot& s: map.spots())
    {
        ASSERT_NEAR(s.position.y, 0.0f, 1e-4f);
    }
    EXPECT_EQ(map.nearest({ 0.0f, 3.0f, 0.0f }), NavMap::kNone);  // no ar
    EXPECT_EQ(map.nearest({ 20.0f, 0.0f, 0.0f }), NavMap::kNone); // fora do mundo
}

TEST(NavMapTest, AEscadaApareceSozinhaEABeiradaNaoLiga)
{
    std::vector<Aabb> boxes = withStairs();
    EXPECT_TRUE(joined(NavMap{ boxes, kBody }, { 0.0f, 0.0f, 4.0f }, { 4.0f, 2.0f, -4.0f }));

    boxes.resize(2);
    EXPECT_FALSE(joined(NavMap{ boxes, kBody }, { 0.0f, 0.0f, 4.0f }, { 4.0f, 2.0f, -4.0f }));
}

TEST(NavMapTest, SoSobeODegrauQueOCorpoVence)
{
    const std::vector<Aabb> boxes = withStairs();
    Walker                  short_ = kBody;
    short_.stepHeight = 0.15f;
    EXPECT_FALSE(joined(NavMap{ boxes, short_ }, { 0.0f, 0.0f, 4.0f }, { 4.0f, 2.0f, -4.0f }));
}

TEST(NavMapTest, PorCimaEPorBaixoDaPonte)
{
    std::vector<Aabb> boxes = withStairs();
    boxes.push_back({ { 2.5f, 1.9f, -3.0f }, { 4.0f, 2.0f, 5.0f } }); // a 1,9 do chao
    const Vec3 above = { 3.2f, 2.0f, 2.0f };
    const Vec3 below = { 3.2f, 0.0f, 2.0f };
    const NavMap map{ boxes, kBody };
    EXPECT_NE(map.nearest(above), map.nearest(below));
    EXPECT_TRUE(joined(map, above, below)); // pela escada

    Walker tall = kBody;
    tall.height = 2.0f;
    const NavMap high{ boxes, tall };
    EXPECT_EQ(high.nearest(below), NavMap::kNone);
    EXPECT_NE(high.nearest(above), NavMap::kNone);
}

// Seja onde for que a grade caia em relacao a ela.
TEST(NavMapTest, PassagemJustaServeAQuemCabeESoAEle)
{
    for (int i = 0; i < 20; ++i)
    {
        const float             x = -1.0f + 0.013f * static_cast<float>(i);
        const std::vector<Aabb> boxes = { kFloor,
                                          { { -5.0f, 0.0f, -0.5f }, { x, 1.5f, 0.5f } },
                                          { { x + 0.85f, 0.0f, -0.5f }, { 5.0f, 1.5f, 0.5f } } };
        EXPECT_TRUE(joined(NavMap{ boxes, kBody }, { 0.0f, 0.0f, 3.0f }, { 0.0f, 0.0f, -3.0f })) << x;

        Walker wide = kBody;
        wide.radius = 0.45f;
        EXPECT_FALSE(joined(NavMap{ boxes, wide }, { 0.0f, 0.0f, 3.0f }, { 0.0f, 0.0f, -3.0f })) << x;
    }
}

// Entre duas paredes que se fecham, onde so se entra raspando. Quem para ali tem de poder ser
// alcancado.
TEST(NavMapTest, AFrestaEmCunhaNaoViraIlha)
{
    std::vector<Aabb> boxes = { kFloor };
    for (int i = 0; i < 12; ++i)
    {
        const float z = -2.0f + 0.1f * static_cast<float>(i);
        const float half = 0.3f + 0.04f * static_cast<float>(i);
        boxes.push_back({ { -2.0f, 0.0f, z }, { -half, 1.5f, z + 0.1f } });
        boxes.push_back({ { half, 0.0f, z }, { 2.0f, 1.5f, z + 0.1f } });
    }
    const NavMap map{ boxes, kBody };
    Vec3         body = { 0.05f, 0.0f, 3.0f };
    for (int i = 0; i < 400; ++i)
    {
        body = body + walk(standing(body, kBody.height, kBody.radius), { 0.0f, 0.0f, -0.05f }, 1.0f, boxes, kBody.stepHeight).displacement;
        ASSERT_TRUE(joined(map, body, { 0.0f, 0.0f, 3.0f })) << body.x << "," << body.z;
    }
    EXPECT_LT(body.z, -0.9f);
}

TEST(NavMapTest, SemOQueMontarFicaVazio)
{
    const std::vector<Aabb> boxes = { kFloor };
    EXPECT_TRUE((NavMap{ {}, kBody }.spots().empty()));
    EXPECT_TRUE((NavMap{ boxes, { .radius = 0.0f } }.spots().empty()));
    EXPECT_TRUE((NavMap{ boxes, kBody, 0.0f }.spots().empty()));
    EXPECT_TRUE((NavMap{ boxes, kBody, 1e-4f }.spots().empty()));
    EXPECT_EQ((NavMap{ {}, kBody }.nearest({})), NavMap::kNone);
}

// Lugares sorteados, com blocos, degraus e lajes. O mapa e o corpo tem de concordar nos dois
// sentidos: o que ele diz, o corpo faz; e onde o corpo vai, ele conhece. So lhe escapa uma
// sobra mais estreita que a celula, e isso e raro.
TEST(NavMapTest, OMapaEOCorpoConcordam)
{
    std::mt19937 random(7);
    const auto   between = [&](const float a, const float b) { return std::uniform_real_distribution<float>(a, b)(random); };
    int          strolls = 0;
    int          climbs = 0;
    int          wandered = 0;
    int          unknown = 0;
    int          leaps = 0; // mudou de ilha sem cair
    for (int world = 0; world < 40; ++world)
    {
        std::vector<Aabb> boxes = { kFloor };
        for (int i = 0; i < 14; ++i)
        {
            const Vec3  at = { between(-5.0f, 4.0f), 0.0f, between(-5.0f, 4.0f) };
            const float height = i % 2 == 0 ? 0.3f * static_cast<float>(1 + i / 4) : between(0.1f, 2.5f);
            const float base = i % 5 == 4 ? between(1.0f, 2.4f) : 0.0f; // lajes soltas
            boxes.push_back({ { at.x, base, at.z }, { at.x + between(0.4f, 3.0f), base + height, at.z + between(0.4f, 3.0f) } });
        }
        const NavMap map{ boxes, kBody };

        for (const Spot& s: map.spots())
        {
            for (const Aabb& box: boxes)
            {
                const auto touch = contact(standing(s.position, kBody.height, kBody.radius), box);
                ASSERT_LT(touch ? touch->depth : 0.0f, 5e-3f) << world;
            }
        }

        // Passeia de lugar em lugar, em passos de jogo.
        uint32_t at = map.nearest({ 0.0f, boxes[0].max.y, 0.0f });
        for (std::size_t i = 0; at == NavMap::kNone && i < map.spots().size(); ++i)
        {
            at = static_cast<uint32_t>(i);
        }
        Vec3 body = map.spots()[at].position;
        for (int i = 0; i < 1500; ++i)
        {
            const uint32_t next = map.spots()[at].neighbours[random() % 8];
            if (next == NavMap::kNone)
            {
                continue;
            }
            const Vec3 goal = map.spots()[next].position;
            for (int n = 0; n < 30; ++n)
            {
                const Vec3  to = { goal.x - body.x, 0.0f, goal.z - body.z };
                const float left = length(to);
                body = body + walk(standing(body, kBody.height, kBody.radius), to * (std::min(0.06f, left) / std::max(left, 1e-6f)),
                                   1.0f, boxes, kBody.stepHeight)
                                  .displacement;
            }
            // So no plano: na quina de um degrau a altura depende de por onde se veio.
            ASSERT_LT(std::hypot(goal.x - body.x, goal.z - body.z), 0.05f) << "mundo " << world << " de " << at << " para " << next;
            climbs += std::fabs(goal.y - map.spots()[at].position.y) > 0.1f;
            at = next;
            ++strolls;
        }

        // Anda ao acaso, e o mapa sempre sabe onde ele esta.
        Vec3     heading = { 1.0f, 0.0f, 0.0f };
        uint32_t island = map.spots()[at].island;
        for (int i = 0; i < 3000; ++i)
        {
            if (i % 40 == 0)
            {
                const float angle = between(0.0f, 6.28f);
                heading = { std::cos(angle), 0.0f, std::sin(angle) };
            }
            const Walk step = walk(standing(body, kBody.height, kBody.radius), heading * 0.06f, 1.0f, boxes, kBody.stepHeight);
            if (!step.grounded)
            {
                heading = -heading; // a beirada
                continue;
            }
            body = body + step.displacement;
            ++wandered;
            const uint32_t now = map.nearest(body);
            if (now == NavMap::kNone)
            {
                ++unknown;
                continue;
            }
            leaps += map.spots()[now].island != island;
            island = map.spots()[now].island;
        }
    }
    EXPECT_GT(strolls, 10000);
    EXPECT_GT(climbs, 200);
    EXPECT_LT(unknown, wandered / 1000);
    EXPECT_LT(leaps, wandered / 1000);
}
