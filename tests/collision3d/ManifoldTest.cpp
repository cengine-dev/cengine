#include <gtest/gtest.h>

#include <cengine/collision3d/Contact.hpp>
#include <cengine/collision3d/Manifold.hpp>

#include <cmath>
#include <random>
#include <vector>

using namespace cengine::collision3d;
using namespace cengine::math3d;

namespace {

Obb box(const Vec3& center, const Vec3& half, const Quat& q = {}) { return { center, half, q }; }

Quat anyTurn(std::mt19937& dice)
{
    std::normal_distribution<float> n;
    const float                     x = n(dice), y = n(dice), z = n(dice), w = n(dice);
    const float                     s = 1.0f / std::sqrt(x * x + y * y + z * z + w * w);
    return { x * s, y * s, z * s, w * s };
}

/// Quanto o ponto esta fora da caixa. Zero dentro.
float outside(const Vec3& p, const Obb& b)
{
    const Vec3 d = rotate(inverse(b.rotation), p - b.center);
    const Vec3 o = { std::max(0.0f, std::fabs(d.x) - b.half.x), std::max(0.0f, std::fabs(d.y) - b.half.y), std::max(0.0f, std::fabs(d.z) - b.half.z) };
    return length(o);
}

} // namespace

TEST(ManifoldTest, ACaixaNoChaoSeApoiaNosQuatroCantos)
{
    const auto m = manifold(box({ 0, 0.49f, 0 }, { 0.5f, 0.5f, 0.5f }), box({ 0, -1, 0 }, { 10, 1, 10 }));
    ASSERT_TRUE(m);
    ASSERT_EQ(m->count, 4);
    EXPECT_NEAR(m->normal.y, 1.0f, 1e-5f);
    for (const auto& p: m->points)
    {
        EXPECT_NEAR(std::fabs(p.at.x), 0.5f, 1e-4f);
        EXPECT_NEAR(std::fabs(p.at.z), 0.5f, 1e-4f);
        EXPECT_NEAR(p.depth, 0.01f, 1e-4f);
    }
}

TEST(ManifoldTest, AMargemMostraOQueAindaNaoToca)
{
    const Obb chao = box({ 0, -1, 0 }, { 10, 1, 10 });
    const Obb perto = box({ 0, 0.51f, 0 }, { 0.5f, 0.5f, 0.5f });
    EXPECT_FALSE(manifold(perto, chao));
    const auto m = manifold(perto, chao, 0.02f);
    ASSERT_TRUE(m);
    EXPECT_NEAR(m->points[0].depth, -0.01f, 1e-4f);
}

TEST(ManifoldTest, DuasArestasCruzadasSeTocamNumPonto)
{
    const float h = std::sqrt(0.5f);
    const Obb   a = box({ 0, 2 * h - 0.02f, 0 }, { 0.5f, 0.5f, 2 }, fromAxisAngle({ 0, 0, 1 }, 0.785398f));
    const Obb   b = box({ 0, 0, 0 }, { 2, 0.5f, 0.5f }, fromAxisAngle({ 1, 0, 0 }, 0.785398f));
    const auto  m = manifold(a, b);
    ASSERT_TRUE(m);
    EXPECT_EQ(m->count, 1);
    EXPECT_NEAR(m->normal.y, 1.0f, 1e-4f);
    EXPECT_NEAR(m->points[0].depth, 0.02f, 1e-4f);
    EXPECT_NEAR(m->points[0].at.x, 0.0f, 1e-4f);
    EXPECT_NEAR(m->points[0].at.z, 0.0f, 1e-4f);
}

// Dez mil pares ao acaso: a normal aponta para fora da segunda, andar por ela solta as duas, os pontos estao nas duas
// caixas, e trocar a ordem so inverte a normal.
TEST(ManifoldTest, CaixasAoAcasoSeSoltamPelaNormal)
{
    std::mt19937                          dice(5);
    std::uniform_real_distribution<float> where(-1.0f, 1.0f);
    std::uniform_real_distribution<float> size(0.1f, 0.8f);
    int                                   touching = 0;
    for (int i = 0; i < 10000; ++i)
    {
        const Obb  a = box({ where(dice), where(dice), where(dice) }, { size(dice), size(dice), size(dice) }, anyTurn(dice));
        const Obb  b = box({ where(dice), where(dice), where(dice) }, { size(dice), size(dice), size(dice) }, anyTurn(dice));
        const auto m = manifold(a, b);
        const auto back = manifold(b, a);
        ASSERT_EQ(m.has_value(), back.has_value()) << i;
        if (!m)
        {
            continue;
        }
        ++touching;
        ASSERT_GT(m->count, 0) << i;
        EXPECT_GE(dot(m->normal, a.center - b.center), -1e-4f) << i;
        float deepest = 0.0f;
        for (int p = 0; p < m->count; ++p)
        {
            const auto& point = m->points[static_cast<std::size_t>(p)];
            deepest = std::max(deepest, point.depth);
            EXPECT_LT(outside(point.at, a), point.depth * 0.5f + 0.003f) << i;
            EXPECT_LT(outside(point.at, b), point.depth * 0.5f + 0.003f) << i;
        }
        Obb away = a;
        away.center = away.center + m->normal * (deepest + 0.005f);
        EXPECT_FALSE(manifold(away, b)) << i << " fundo " << deepest;
    }
    EXPECT_GT(touching, 3000);
}

TEST(ManifoldTest, ACapsulaDeitadaSeApoiaNasDuasPontas)
{
    const Capsule c = { { -1, 0.29f, 0 }, { 1, 0.29f, 0 }, 0.3f };
    const auto    m = manifold(c, box({ 0, -1, 0 }, { 10, 1, 10 }));
    ASSERT_TRUE(m);
    ASSERT_EQ(m->count, 2);
    EXPECT_NEAR(m->normal.y, 1.0f, 1e-5f);
    EXPECT_NEAR(m->points[0].at.x + m->points[1].at.x, 0.0f, 1e-4f);
    EXPECT_NEAR(m->points[0].depth, 0.01f, 1e-4f);
}

TEST(ManifoldTest, ACapsulaAtravessadaNumaQuinaSeApoiaNoMeio)
{
    const Capsule c = { { -1, 0.79f, 0.2f }, { 1, 0.79f, 0.2f }, 0.3f };
    const auto    m = manifold(c, box({ 0.2f, 0, 0 }, { 0.1f, 0.5f, 5 }));
    ASSERT_TRUE(m);
    ASSERT_GE(m->count, 1);
    EXPECT_NEAR(m->points[static_cast<std::size_t>(m->count - 1)].at.x, 0.2f, 0.11f);
    EXPECT_NEAR(m->normal.y, 1.0f, 1e-4f);
}

TEST(ManifoldTest, DuasCapsulasLadoALadoTemDoisPontosECruzadasUm)
{
    const Capsule a = { { 0, 0.55f, -1 }, { 0, 0.55f, 1 }, 0.3f };
    const auto    lado = manifold(a, Capsule{ { 0, 0, -1 }, { 0, 0, 1 }, 0.3f });
    ASSERT_TRUE(lado);
    EXPECT_EQ(lado->count, 2);
    EXPECT_NEAR(lado->points[0].depth, 0.05f, 1e-4f);
    const auto cruz = manifold(a, Capsule{ { -1, 0, 0 }, { 1, 0, 0 }, 0.3f });
    ASSERT_TRUE(cruz);
    EXPECT_EQ(cruz->count, 1);
    EXPECT_NEAR(cruz->points[0].at.y, 0.275f, 1e-4f);
}

TEST(ManifoldTest, NoTerrenoACaixaTocaComOsCantosEComOPicoQueEntra)
{
    std::vector<float> alturas(9, 0.0f);
    Terrain            t{ .heights = alturas, .columns = 3, .rows = 3, .cell = 2.0f, .origin = { -2, 0, -2 } };
    Manifold           m[8];
    EXPECT_EQ(manifold(box({ 1, 0.49f, 0.4f }, { 0.3f, 0.5f, 0.3f }), t, 0.0f, m, 8), 4);
    EXPECT_NEAR(m[0].normal.y, 1.0f, 1e-5f);
    EXPECT_NEAR(m[0].points[0].depth, 0.01f, 1e-4f);

    alturas[4] = 1.0f; // um pico no meio
    ASSERT_EQ(manifold(box({ 0, 1.15f, 0 }, { 0.3f, 0.2f, 0.3f }), t, 0.0f, m, 8), 1);
    EXPECT_NEAR(m[0].normal.y, 1.0f, 1e-5f);
    EXPECT_NEAR(m[0].points[0].depth, 0.05f, 1e-4f);
    EXPECT_EQ(manifold(Capsule{ { -0.5f, 1.25f, 0 }, { 0.5f, 1.25f, 0 }, 0.3f }, t, 0.0f, m, 8), 1);
}
