#include <cengine/navigation3d/NavMap.hpp>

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

float flat(const Vec3& a, const Vec3& b) { return std::hypot(a.x - b.x, a.z - b.z); }

float lengthOf(const Vec3& from, const Path& path)
{
    float total = 0.0f;
    Vec3  at = from;
    for (const Vec3& p: path.points)
    {
        total += length(p - at);
        at = p;
    }
    return total;
}

/// Um passo de jogo na direcao de `goal`, com a gravidade puxando.
Vec3 stepTo(const Vec3& body, const Vec3& goal, const std::vector<Aabb>& boxes)
{
    const float left = flat(body, goal);
    const Vec3  way = Vec3{ goal.x - body.x, 0.0f, goal.z - body.z } * (std::min(0.06f, left) / std::max(left, 1e-6f));
    return body + walk(standing(body, kBody.height, kBody.radius), way - Vec3{ 0.0f, 0.05f, 0.0f }, 1.0f, boxes, kBody.stepHeight).displacement;
}

} // namespace

TEST(PathTest, SemNadaNoMeioVaiReto)
{
    const std::vector<Aabb> boxes = { kFloor };
    const NavMap            map{ boxes, kBody };
    const Path              path = map.path({ -4.03f, 0.0f, -3.0f }, { 3.0f, 0.0f, 4.07f });
    ASSERT_EQ(path.points.size(), 1u);
    EXPECT_TRUE(path.reaches);
    EXPECT_EQ(path.points[0].x, 3.0f); // o destino pedido, e nao o meio da celula
    EXPECT_EQ(path.points[0].z, 4.07f);
}

TEST(PathTest, DobraRenteAQuinaSemZigueZague)
{
    const std::vector<Aabb> boxes = { kFloor, { { -3.0f, 0.0f, -0.5f }, { 2.0f, 1.5f, 0.5f } } };
    const NavMap            map{ boxes, kBody };
    const Vec3              from = { 0.5f, 0.0f, 3.0f };
    const Path              path = map.path(from, { 0.5f, 0.0f, -3.0f });
    ASSERT_TRUE(path.reaches);
    EXPECT_LE(path.points.size(), 4u);
    // O mais curto que ha, pelas duas quinas da direita com o raio de folga.
    const float best = 2.0f * std::hypot(2.4f - 0.5f, 3.0f - 0.5f) + 1.0f;
    EXPECT_LT(lengthOf(from, path), best * 1.05f);
    for (const Vec3& p: path.points)
    {
        EXPECT_GE(p.x, 0.4f); // pela ponta de perto
    }
}

TEST(PathTest, SobeEDesceAEscadaSemSerAvisado)
{
    std::vector<Aabb> boxes = { kFloor, { { -5.0f, 0.0f, -5.0f }, { 5.0f, 2.0f, -3.0f } } };
    for (int i = 0; i < 9; ++i)
    {
        boxes.push_back({ { 2.0f, 0.0f, -3.0f }, { 4.0f, 0.2f * static_cast<float>(i + 1), 0.6f - 0.4f * static_cast<float>(i) } });
    }
    const NavMap map{ boxes, kBody };
    const Vec3   up = { -4.0f, 2.0f, -4.0f };
    const Vec3   down = { -4.0f, 0.0f, 0.0f };
    for (const auto& [from, to]: { std::pair{ down, up }, std::pair{ up, down } })
    {
        ASSERT_TRUE(map.path(from, to).reaches);
        Vec3 body = from;
        for (int i = 0; i < 600 && flat(body, to) > 0.05f; ++i)
        {
            const Path path = map.path(body, to);
            ASSERT_FALSE(path.points.empty());
            body = stepTo(body, path.points.front(), boxes);
        }
        EXPECT_LT(length(body - to), 0.06f);
    }
}

TEST(PathTest, SemComoChegarVaiAteOMaisPertoEAvisa)
{
    const std::vector<Aabb> boxes = { kFloor,
                                      { { 1.0f, 0.0f, 1.0f }, { 4.0f, 1.5f, 1.3f } },
                                      { { 1.0f, 0.0f, 3.7f }, { 4.0f, 1.5f, 4.0f } },
                                      { { 1.0f, 0.0f, 1.3f }, { 1.3f, 1.5f, 3.7f } },
                                      { { 3.7f, 0.0f, 1.3f }, { 4.0f, 1.5f, 3.7f } } };
    const NavMap map{ boxes, kBody };
    const Path   path = map.path({ -4.0f, 0.0f, 2.5f }, { 1.8f, 0.0f, 2.5f }); // dentro do quarto
    EXPECT_FALSE(path.reaches);
    ASSERT_FALSE(path.points.empty());
    EXPECT_NEAR(path.points.back().x, 0.6f, 0.15f); // do outro lado da parede
    EXPECT_NEAR(path.points.back().z, 2.5f, 0.15f);

    // Quem se persegue esta no ar: vai para debaixo dele.
    const Path below = map.path({ -4.0f, 0.0f, -4.0f }, { 0.0f, 3.0f, -4.0f });
    EXPECT_FALSE(below.reaches);
    ASSERT_FALSE(below.points.empty());
    EXPECT_LT(flat(below.points.back(), { 0.0f, 0.0f, -4.0f }), 0.2f);

    EXPECT_TRUE(map.path({ 0.0f, 3.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }).points.empty()); // quem parte esta no ar
}

TEST(PathTest, CelulaGrandeNaoAtravessaParede)
{
    const std::vector<Aabb> boxes = { kFloor, { { -5.0f, 0.0f, -0.05f }, { 5.0f, 1.5f, 0.05f } } };
    const NavMap            map{ boxes, kBody, 0.5f };
    for (float x = -4.0f; x < 4.0f; x += 0.07f)
    {
        ASSERT_FALSE(map.path({ x, 0.0f, 0.46f }, { x, 0.0f, -0.46f }).reaches) << x;
    }
}

TEST(PathTest, AMesmaPerguntaDaAMesmaResposta)
{
    const std::vector<Aabb> boxes = { kFloor, { { -2.0f, 0.0f, -2.0f }, { 2.0f, 1.5f, 2.0f } } };
    const NavMap            map{ boxes, kBody };
    const NavMap            twin{ boxes, kBody };
    const Vec3              from = { -3.0f, 0.0f, -3.0f }; // os dois lados empatam
    const Vec3              to = { 3.0f, 0.0f, 3.0f };
    const Path              a = map.path(from, to);
    const Path              b = twin.path(from, to);
    ASSERT_EQ(a.points.size(), b.points.size());
    for (std::size_t i = 0; i < a.points.size(); ++i)
    {
        EXPECT_EQ(a.points[i].x, b.points[i].x);
        EXPECT_EQ(a.points[i].z, b.points[i].z);
    }
}

// Lugares sorteados, com blocos, degraus e lajes. Se ele diz que chega, o corpo tem de chegar:
// perguntando a cada passo, e tambem seguindo o caminho inteiro sem perguntar de novo.
TEST(PathTest, QuemSegueChega)
{
    std::mt19937 random(11);
    const auto   between = [&](const float a, const float b) { return std::uniform_real_distribution<float>(a, b)(random); };
    int          trips = 0;
    int          lostAsking = 0;
    int          lostFollowing = 0;
    for (int world = 0; world < 60; ++world)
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
        for (int i = 0; i < 40; ++i)
        {
            const Vec3 from = map.spots()[random() % map.spots().size()].position;
            const Vec3 to = map.spots()[random() % map.spots().size()].position;
            const Path plan = map.path(from, to);
            ASSERT_FALSE(plan.points.empty());
            const bool same = map.spots()[map.nearest(from)].island == map.spots()[map.nearest(to)].island;
            ASSERT_TRUE(plan.reaches || !same);
            if (!plan.reaches)
            {
                continue;
            }
            ++trips;

            Vec3 body = from;
            for (int n = 0; n < 900 && flat(body, to) > 0.05f; ++n)
            {
                const Path now = map.path(body, to);
                if (now.points.empty())
                {
                    break;
                }
                body = stepTo(body, now.points.front(), boxes);
            }
            lostAsking += flat(body, to) > 0.05f;

            body = from;
            for (const Vec3& p: plan.points)
            {
                for (int n = 0; n < 400 && flat(body, p) > 0.05f; ++n)
                {
                    body = stepTo(body, p, boxes);
                }
            }
            lostFollowing += flat(body, to) > 0.05f;
        }
    }
    EXPECT_GT(trips, 500);
    EXPECT_LE(lostAsking, trips / 200) << "de " << trips;
    EXPECT_LE(lostFollowing, trips / 200) << "de " << trips;
}
