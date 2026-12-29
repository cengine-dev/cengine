#include <gtest/gtest.h>

#include <cmath>
#include <limits>

// O windows.h define estas duas, vazias: um campo com um destes nomes some no jogo, e so nele.
#define near
#define far
#include <cengine/audio3d/Hearing.hpp>
#undef near
#undef far

using namespace cengine::audio3d;

namespace {

constexpr float kNaN = std::numeric_limits<float>::quiet_NaN();
constexpr float kInf = std::numeric_limits<float>::infinity();

Heard ouvir(const Vec3& onde, const float alcance = 10.0f, const float perto = 1.0f)
{
    return hear({}, { .position = onde, .range = alcance, .nearRange = perto });
}

} // namespace

TEST(HearingTest, PertoECheioELongeESilencio)
{
    EXPECT_FLOAT_EQ(ouvir({ 0, 0, 0 }).volume, 1.0f);
    EXPECT_FLOAT_EQ(ouvir({ 0, 0, 1 }).volume, 1.0f);
    EXPECT_FLOAT_EQ(ouvir({ 0, 0, 5.5f }).volume, 0.25f); // metade do caminho
    EXPECT_FLOAT_EQ(ouvir({ 0, 0, 10 }).volume, 0.0f);
    EXPECT_FLOAT_EQ(ouvir({ 0, 0, 50 }).volume, 0.0f);
}

TEST(HearingTest, OVolumeSoCaiESemDegrau)
{
    float antes = 1.0f;
    for (float z = 0.0f; z <= 11.0f; z += 0.01f)
    {
        const float agora = ouvir({ 0, 0, z }).volume;
        EXPECT_LE(agora, antes) << z;
        EXPECT_LT(antes - agora, 0.01f) << z;
        antes = agora;
    }
    EXPECT_EQ(antes, 0.0f);
}

TEST(HearingTest, CadaLadoNoSeuLugar)
{
    EXPECT_GT(ouvir({ 5, 0, 0 }).pan, 0.9f);
    EXPECT_LT(ouvir({ -5, 0, 0 }).pan, -0.9f);
    EXPECT_FLOAT_EQ(ouvir({ 0, 0, 5 }).pan, 0.0f);
    EXPECT_FLOAT_EQ(ouvir({ 0, 5, 0 }).pan, 0.0f); // acima nao tem lado
    EXPECT_FLOAT_EQ(ouvir({ 5, 0, 0 }).pan, -ouvir({ -5, 0, 0 }).pan);
}

TEST(HearingTest, OLadoEODeQuemOuve)
{
    // De costas, o que estava a direita fica a esquerda. O tamanho do vetor nao conta.
    const Listener deCostas{ .position = { 100, 0, 0 }, .right = { -7, 0, 0 } };
    const Heard    h = hear(deCostas, { .position = { 105, 0, 0 }, .range = 10.0f });
    EXPECT_FLOAT_EQ(h.pan, ouvir({ -5, 0, 0 }).pan);
    EXPECT_FLOAT_EQ(h.volume, ouvir({ 5, 0, 0 }).volume);
}

TEST(HearingTest, PassarPorCimaNaoPulaDeLado)
{
    EXPECT_FLOAT_EQ(ouvir({ 0, 0, 0 }).pan, 0.0f);
    float antes = ouvir({ -3, 0, 0 }).pan;
    for (float x = -3.0f; x <= 3.0f; x += 0.01f)
    {
        const float agora = ouvir({ x, 0, 0 }).pan;
        EXPECT_GE(agora, antes) << x;
        EXPECT_LT(agora - antes, 0.02f) << x;
        antes = agora;
    }
}

TEST(HearingTest, SemTamanhoNaoDividePorZero)
{
    const Heard h = ouvir({ 0, 0, 0 }, 10.0f, 0.0f);
    EXPECT_FLOAT_EQ(h.volume, 1.0f);
    EXPECT_FLOAT_EQ(h.pan, 0.0f);
}

TEST(HearingTest, PertoMaiorQueOAlcanceValeOAlcance)
{
    EXPECT_FLOAT_EQ(ouvir({ 0, 0, 1.9f }, 2.0f, 5.0f).volume, 1.0f);
    EXPECT_FLOAT_EQ(ouvir({ 0, 0, 2.1f }, 2.0f, 5.0f).volume, 0.0f);
}

TEST(HearingTest, OQueNaoFazSentidoESilencio)
{
    for (const Heard h: { ouvir({ 0, 0, 0 }, 0.0f), ouvir({ 0, 0, 0 }, -1.0f), ouvir({ 0, 0, 0 }, kNaN),
                          ouvir({ kNaN, 0, 0 }), ouvir({ kInf, 0, 0 }), ouvir({ kInf, 0, 0 }, kInf),
                          ouvir({ 1, 0, 0 }, kInf), ouvir({ 1, 0, 0 }, 10.0f, kNaN),
                          ouvir({ 1, 0, 0 }, 10.0f, kInf) })
    {
        EXPECT_EQ(h.volume, 0.0f);
        EXPECT_EQ(h.pan, 0.0f);
    }
}

TEST(HearingTest, QuemNaoTemLadoOuveDoMeio)
{
    for (const Vec3 direita: { Vec3{}, Vec3{ kNaN, 0, 0 } })
    {
        const Heard h = hear({ .right = direita }, { .position = { 3, 0, 0 }, .range = 5.0f });
        EXPECT_FLOAT_EQ(h.volume, 0.25f);
        EXPECT_EQ(h.pan, 0.0f);
    }
}
