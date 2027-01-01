#include <gtest/gtest.h>

#include <cmath>
#include <random>

#include <cengine/math3d/Math.hpp>

// O giro entre duas direcoes, e o giro ao contrario (task 70).

namespace {

using namespace cengine::math3d;

struct Sorte
{
    std::mt19937 motor{ 70 };
    Vec3         vetor()
    {
        std::uniform_real_distribution<float> s(-1.0f, 1.0f);
        const Vec3                            v = { s(motor), s(motor), s(motor) };
        return length(v) > 0.1f ? v : Vec3{ 0.3f, 0.4f, 0.5f };
    }
};

float angulo(const Quat& q) { return 2.0f * std::atan2(length({ q.x, q.y, q.z }), std::fabs(q.w)); }

TEST(TurnTest, LevaUmaDirecaoAOutraPeloMenorCaminho)
{
    Sorte s;
    for (int i = 0; i < 20000; ++i)
    {
        const Vec3 a = s.vetor() * 3.0f, b = s.vetor() * 0.2f; // o comprimento nao conta
        const Quat q = fromTo(a, b);
        ASSERT_LT(length(rotate(q, normalized(a)) - normalized(b)), 1e-5f) << i;
        ASSERT_NEAR(angulo(q), std::atan2(length(cross(a, b)), dot(a, b)), 1e-3f) << i;
    }
}

TEST(TurnTest, IguaisNaoGiramEOpostasDaoMeiaVolta)
{
    Sorte s;
    for (int i = 0; i < 2000; ++i)
    {
        const Vec3 a = s.vetor();
        ASSERT_LT(angulo(fromTo(a, a * 2.0f)), 1e-3f) << i;
        ASSERT_LT(length(rotate(fromTo(a, -a), a) + a), 1e-4f) << i;
    }
    EXPECT_LT(length(rotate(fromTo({ 0, 1, 0 }, { 0, -1, 0 }), { 0, 1, 0 }) - Vec3{ 0, -1, 0 }), 1e-6f);
    EXPECT_EQ(fromTo({}, { 0, 1, 0 }).w, 1.0f);
}

TEST(TurnTest, OContrarioDesfaz)
{
    Sorte s;
    for (int i = 0; i < 2000; ++i)
    {
        const Quat q = fromAxisAngle(s.vetor(), 9.0f * s.vetor().x);
        const Vec3 v = s.vetor();
        ASSERT_LT(length(rotate(inverse(q), rotate(q, v)) - v), 1e-5f) << i;
    }
}

} // namespace
