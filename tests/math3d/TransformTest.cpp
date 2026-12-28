#include <gtest/gtest.h>

#include <cmath>
#include <numbers>

#include <cengine/camera3d/Camera.hpp>
#include <cengine/math3d/Transform.hpp>

using namespace cengine::math3d;

namespace {

constexpr float kPi = std::numbers::pi_v<float>;
constexpr Vec3  kUp = { 0.0f, 1.0f, 0.0f };

void esperaPerto(const Vec3& obtido, const Vec3& esperado, const float erro = 1e-5f)
{
    EXPECT_NEAR(obtido.x, esperado.x, erro);
    EXPECT_NEAR(obtido.y, esperado.y, erro);
    EXPECT_NEAR(obtido.z, esperado.z, erro);
}

/// Leva uma DIRECAO pela matriz (a translacao nao conta).
Vec3 transformDirection(const Mat4& m, const Vec3& d)
{
    return { m.m[0] * d.x + m.m[4] * d.y + m.m[8] * d.z, m.m[1] * d.x + m.m[5] * d.y + m.m[9] * d.z,
             m.m[2] * d.x + m.m[6] * d.y + m.m[10] * d.z };
}

/// Leva um PONTO pela matriz (a translacao conta).
Vec3 transformPoint(const Mat4& m, const Vec3& point)
{
    return transformDirection(m, point) + Vec3{ m.m[12], m.m[13], m.m[14] };
}

} // namespace

TEST(Math3dTest, GirarNoventaGrausEmYLevaZParaX)
{
    esperaPerto(rotate(fromAxisAngle(kUp, kPi / 2.0f), { 0.0f, 0.0f, 1.0f }), { 1.0f, 0.0f, 0.0f });
}

TEST(Math3dTest, OEixoNaoPrecisaSerUnitario)
{
    esperaPerto(rotate(fromAxisAngle({ 0.0f, 7.0f, 0.0f }, kPi / 2.0f), { 0.0f, 0.0f, 1.0f }), { 1.0f, 0.0f, 0.0f });
}

TEST(Math3dTest, EntradaSemDirecaoNaoViraNaN)
{
    esperaPerto(normalized({}), {});
    esperaPerto(rotate(fromAxisAngle({}, 1.0f), { 1.0f, 2.0f, 3.0f }), { 1.0f, 2.0f, 3.0f });
}

TEST(Math3dTest, ComporRotacoesAplicaADaDireitaPrimeiro)
{
    const Quat emX = fromAxisAngle({ 1.0f, 0.0f, 0.0f }, kPi / 2.0f);
    const Quat emY = fromAxisAngle(kUp, kPi / 2.0f);

    // +Y vai a +Z (em X) e de la a +X (em Y). Na ordem trocada pararia em +Z.
    esperaPerto(rotate(emY * emX, kUp), { 1.0f, 0.0f, 0.0f });
    esperaPerto(rotate(emX * emY, kUp), { 0.0f, 0.0f, 1.0f });
}

TEST(Math3dTest, GirarUmPoucoPorQuadroNaoDeformaDepoisDeMuitosQuadros)
{
    const Quat passo = fromAxisAngle({ 1.0f, 2.0f, 3.0f }, 0.01f);
    Quat       acumulada = {};
    for (int i = 0; i < 100000; ++i)
    {
        acumulada = passo * acumulada;
    }
    EXPECT_NEAR(length(rotate(acumulada, { 1.0f, 0.0f, 0.0f })), 1.0f, 1e-4f);
}

TEST(TransformTest, OPadraoEAIdentidade)
{
    const Mat4 obtida = matrix({});
    const Mat4 identidade = Mat4::identity();
    for (int i = 0; i < 16; ++i)
    {
        EXPECT_FLOAT_EQ(obtida.m[i], identidade.m[i]);
    }
}

TEST(TransformTest, EscalaDepoisGiraDepoisMove)
{
    const Transform t = { { 10.0f, 0.0f, 0.0f }, fromAxisAngle(kUp, kPi / 2.0f), { 1.0f, 1.0f, 2.0f } };

    // (0,0,1) -> escala (0,0,2) -> gira (2,0,0) -> move (12,0,0)
    esperaPerto(transformPoint(matrix(t), { 0.0f, 0.0f, 1.0f }), { 12.0f, 0.0f, 0.0f });
}

TEST(TransformTest, DirecaoIgnoraAPosicao)
{
    const Mat4 m = matrix({ .position = { 5.0f, 6.0f, 7.0f } });
    esperaPerto(transformDirection(m, kUp), kUp);
}

TEST(TransformTest, OFilhoAcompanhaPosicaoGiroEEscalaDoPai)
{
    const Transform pai = { { 0.0f, 1.0f, 0.0f }, fromAxisAngle(kUp, kPi / 2.0f), { 2.0f, 2.0f, 2.0f } };
    const Transform filho = { .position = { 0.0f, 0.0f, 3.0f } };

    const Mat4 mundo = attach(matrix(pai), filho);

    esperaPerto(position(mundo), { 6.0f, 1.0f, 0.0f });                               // 3 * escala 2, girado
    esperaPerto(transformDirection(mundo, { 0.0f, 0.0f, 1.0f }), { 2.0f, 0.0f, 0.0f }); // girou e cresceu junto
}

TEST(TransformTest, PrenderEmCadeiaAcumula)
{
    const Transform passo = { .position = { 1.0f, 0.0f, 0.0f }, .rotation = fromAxisAngle(kUp, kPi / 2.0f) };

    // Andar 1 e virar a esquerda, quatro vezes: volta ao ponto de partida.
    Mat4 mundo = Mat4::identity();
    for (int i = 0; i < 4; ++i)
    {
        mundo = attach(mundo, passo);
    }
    esperaPerto(position(mundo), {});
    esperaPerto(transformDirection(mundo, { 1.0f, 0.0f, 0.0f }), { 1.0f, 0.0f, 0.0f });
}

TEST(TransformTest, EscalaDesigualNoPaiEntortaOFilhoGirado)
{
    // O motivo de o pai ser matriz: este resultado nao cabe num `Transform`.
    const Mat4 pai = matrix({ .scale = { 3.0f, 1.0f, 1.0f } });
    const Mat4 mundo = attach(pai, { .rotation = fromAxisAngle({ 0.0f, 0.0f, 1.0f }, kPi / 4.0f) });

    const Vec3 x = transformDirection(mundo, { 1.0f, 0.0f, 0.0f });
    const Vec3 y = transformDirection(mundo, { 0.0f, 1.0f, 0.0f });
    EXPECT_LT(dot(x, y), -1.0f); // eixos que eram perpendiculares deixaram de ser
}

TEST(TransformTest, ACameraEOMundoFalamOsMesmosTipos)
{
    const cengine::camera3d::Orbit orbita = { .target = position(matrix({ .position = { 1.0f, 2.0f, 3.0f } })) };
    const Mat4                     vista = cengine::camera3d::view(orbita);

    // O alvo cai no eixo da camera, a `distance` a frente dela (-Z).
    esperaPerto(transformPoint(vista, orbita.target), { 0.0f, 0.0f, -orbita.distance });
}

TEST(Math3dTest, AInversaDesfazAMatriz)
{
    const Transform pose = { { 3.0f, -2.0f, 5.0f }, fromAxisAngle({ 1.0f, 2.0f, 3.0f }, 0.7f), { 2.0f, 0.5f, 1.5f } };
    const Mat4      camera = cengine::camera3d::perspective(1.0f, 1.6f, 0.1f, 100.0f);

    for (const Mat4& m: { Mat4::identity(), matrix(pose), camera, multiply(camera, matrix(pose)) })
    {
        const auto volta = inverse(m);
        ASSERT_TRUE(volta);
        for (const Mat4& produto: { multiply(m, *volta), multiply(*volta, m) })
        {
            for (int i = 0; i < 16; ++i)
            {
                EXPECT_NEAR(produto.m[i], Mat4::identity().m[i], 1e-3f) << i;
            }
        }
    }
}

TEST(Math3dTest, OQueAchataOEspacoNaoTemInversa)
{
    EXPECT_FALSE(inverse(Mat4{}));
    EXPECT_FALSE(inverse(matrix(Transform{ {}, {}, { 1.0f, 0.0f, 1.0f } })));
}
