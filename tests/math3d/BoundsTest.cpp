#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <random>
#include <vector>

#include <cengine/camera3d/Camera.hpp>
#include <cengine/math3d/Bounds.hpp>
#include <cengine/math3d/Transform.hpp>

// O que aparece na tela nunca pode ser deixado de fora (task 65). Os sorteios comparam com a conta
// direta: o ponto levado pela matriz, dentro ou fora do que a placa desenha.

namespace {

using namespace cengine::math3d;
using cengine::camera3d::Look;

struct Sorte
{
    std::mt19937 motor{ 65 };
    float        entre(const float a, const float b) { return std::uniform_real_distribution<float>(a, b)(motor); }
    Vec3         ponto(const float ate) { return { entre(-ate, ate), entre(-ate, ate), entre(-ate, ate) }; }
};

Vec3 levado(const Mat4& m, const Vec3& p) { return transformed(m, Sphere{ p, 0.0f }).center; }

bool naTela(const Mat4& m, const Vec3& p, const bool comPerto = true)
{
    const auto linha = [&](const int l) { return m.m[l] * p.x + m.m[4 + l] * p.y + m.m[8 + l] * p.z + m.m[12 + l]; };
    const float w = linha(3);
    return std::fabs(linha(0)) <= w && std::fabs(linha(1)) <= w && linha(2) <= w && (!comPerto || linha(2) >= 0.0f);
}

Mat4 camera(Sorte& s)
{
    const Look olhos{ .position = s.ponto(30.0f), .yaw = s.entre(-3.1f, 3.1f), .pitch = s.entre(-1.5f, 1.5f) };
    return multiply(cengine::camera3d::perspective(s.entre(0.4f, 1.6f), s.entre(0.6f, 2.4f), 0.1f, 100.0f), view(olhos));
}

TEST(BoundsTest, NadaQueApareceFicaDeFora)
{
    Sorte s;
    int   dentro = 0, fora = 0;
    for (int i = 0; i < 4000; ++i)
    {
        const Mat4    vp = camera(s);
        const Frustum vista = frustumOf(vp);
        const Sphere  bola{ s.ponto(50.0f), s.entre(0.1f, 6.0f) };
        const bool    toca = touches(vista, bola);
        (toca ? dentro : fora) += 1;
        for (int k = 0; k < 60 && !toca; ++k)
        {
            const Vec3 p = bola.center + normalized(s.ponto(1.0f)) * bola.radius;
            ASSERT_FALSE(naTela(vp, p)) << "caso " << i;
        }
    }
    EXPECT_GT(dentro, 200);
    EXPECT_GT(fora, 1000) << "se nada fica de fora, nao se poupou nada";
}

TEST(BoundsTest, OQueEstaAtrasOuDoLadoFicaDeFora)
{
    const Frustum vista = frustumOf(multiply(cengine::camera3d::perspective(1.0f, 1.0f, 0.1f, 50.0f), view(Look{})));
    EXPECT_TRUE(touches(vista, { { 0.0f, 0.0f, -10.0f }, 1.0f }));
    EXPECT_FALSE(touches(vista, { { 0.0f, 0.0f, 3.0f }, 1.0f }));
    EXPECT_FALSE(touches(vista, { { 20.0f, 0.0f, -10.0f }, 1.0f }));
    EXPECT_FALSE(touches(vista, { { 0.0f, 0.0f, -53.0f }, 1.0f }));
    EXPECT_TRUE(touches(vista, { { 0.0f, 0.0f, 0.5f }, 1.0f })); // a camera esta dentro dela
}

// O caso da sombra: quem esta entre a luz e o lugar faz sombra nele.
TEST(BoundsTest, AbertaParaQuemOlhaNaoPerdeOQueEstaAntes)
{
    const Mat4 daLuz = multiply(cengine::camera3d::orthographic(5.0f, 1.0f, 0.1f, 10.0f), view(Look{}));
    const Sphere atras{ { 0.0f, 0.0f, 40.0f }, 1.0f };
    EXPECT_FALSE(touches(frustumOf(daLuz), atras));
    const Frustum aberta = openTowardViewer(frustumOf(daLuz));
    EXPECT_TRUE(touches(aberta, atras));
    EXPECT_FALSE(touches(aberta, { { 9.0f, 0.0f, 40.0f }, 1.0f }));
    EXPECT_FALSE(touches(aberta, { { 0.0f, 0.0f, -15.0f }, 1.0f }));

    Sorte s;
    for (int i = 0; i < 4000; ++i)
    {
        const Sphere bola{ s.ponto(15.0f), s.entre(0.1f, 3.0f) };
        for (int k = 0; k < 30 && !touches(aberta, bola); ++k)
        {
            ASSERT_FALSE(naTela(daLuz, bola.center + normalized(s.ponto(1.0f)) * bola.radius, false));
        }
    }
}

TEST(BoundsTest, AEsferaEnvolveTodosOsPontosEmQualquerPose)
{
    Sorte s;
    for (int i = 0; i < 300; ++i)
    {
        std::vector<Vec3> pontos(40);
        for (Vec3& p: pontos)
        {
            p = s.ponto(3.0f);
        }
        const Sphere daMalha = enclosing(pontos);
        // Escala desigual, e um filho girado dentro de um pai achatado, que entorta.
        const Transform pai{ .position = s.ponto(20.0f), .rotation = fromAxisAngle(s.ponto(1.0f), s.entre(0.0f, 6.0f)),
                             .scale = { s.entre(0.1f, 4.0f), s.entre(0.1f, 4.0f), s.entre(0.1f, 4.0f) } };
        const Transform filho{ .rotation = fromAxisAngle(s.ponto(1.0f), s.entre(0.0f, 6.0f)), .scale = { 1.0f, s.entre(0.2f, 3.0f), 1.0f } };
        const Mat4      mundo = multiply(matrix(pai), matrix(filho));
        const Sphere    noMundo = transformed(mundo, daMalha);
        for (const Vec3& p: pontos)
        {
            ASSERT_LE(length(levado(mundo, p) - noMundo.center), noMundo.radius * 1.0001f + 1e-4f) << "caso " << i;
        }
    }
}

TEST(BoundsTest, AEscalaIgualNaoIncha)
{
    const Sphere bola = transformed(matrix({ .position = { 1.0f, 2.0f, 3.0f }, .rotation = fromAxisAngle({ 1.0f, 1.0f, 0.0f }, 0.8f),
                                             .scale = { 2.0f, 2.0f, 2.0f } }),
                                    { {}, 1.5f });
    EXPECT_NEAR(bola.radius, 3.0f, 1e-4f);
}

TEST(BoundsTest, AsVaziasNaoContamEADesconhecidaTocaEmTudo)
{
    const Sphere  sem;
    const Sphere  todas[] = { sem, { { -1.0f, 0.0f, 0.0f }, 1.0f }, { { 3.0f, 0.0f, 0.0f }, 0.5f } };
    const Sphere  uma = enclosing(todas);
    const Frustum vista = frustumOf(multiply(cengine::camera3d::perspective(1.0f, 1.0f, 0.1f, 50.0f), view(Look{})));
    EXPECT_NEAR(uma.center.x, 0.75f, 1e-5f);
    EXPECT_NEAR(uma.radius, 2.75f, 1e-5f);
    EXPECT_LT(enclosing(std::span<const Sphere>{}).radius, 0.0f);
    EXPECT_FALSE(touches(vista, sem));

    const Sphere desconhecida{ {}, std::numeric_limits<float>::infinity() };
    EXPECT_TRUE(touches(vista, transformed(matrix({ .position = { 0.0f, 0.0f, 500.0f }, .scale = {} }), desconhecida)));
    EXPECT_TRUE(std::isinf(enclosing(std::vector<Sphere>{ todas[1], desconhecida }).radius));
}

} // namespace
