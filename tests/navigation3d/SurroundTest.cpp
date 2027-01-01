// O cerco (task 73): muitos atras de um so, e cada um de um lado.

#include <cengine/navigation3d/Surround.hpp>

#include <cengine/collision3d/Crowd.hpp>
#include <cengine/collision3d/Walk.hpp>
#include <cengine/navigation3d/Follower.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

namespace {

using namespace cengine::navigation3d;
using namespace cengine::collision3d;
using namespace cengine::math3d;

constexpr float kDt = 1.0f / 60.0f;
constexpr float kRaio = 0.4f;
constexpr float kGraus = 180.0f / std::numbers::pi_v<float>;

float noPlano(const Vec3& a, const Vec3& b) { return std::hypot(a.x - b.x, a.z - b.z); }

/// Quanto do circulo em volta do alvo esta tomado, em graus: a volta toda menos o maior vao.
float arco(const Vec3& alvo, const std::vector<Vec3>& corpos)
{
    std::vector<float> lados;
    for (const Vec3& c: corpos)
    {
        lados.push_back(std::atan2(c.x - alvo.x, c.z - alvo.z) * kGraus);
    }
    std::ranges::sort(lados);
    float vao = lados.front() + 360.0f - lados.back();
    for (std::size_t i = 1; i < lados.size(); ++i)
    {
        vao = std::max(vao, lados[i] - lados[i - 1]);
    }
    return 360.0f - vao;
}

/// Um jogo em miniatura: um alvo, e quem o cerca, com o mapa, o `Follower` e o `separate`.
struct Luta
{
    std::vector<Aabb>     caixas;
    NavMap                mapa;
    Vec3                  alvo = {};
    std::vector<Vec3>     pes;
    std::vector<Follower> trajetos;
    SurroundSettings      ajuste;
    float                 passo = 3.0f;

    Luta(std::vector<Aabb> lugar, std::vector<Vec3> onde)
        : caixas(std::move(lugar)), mapa(caixas, { .radius = kRaio }), pes(std::move(onde)), trajetos(pes.size())
    {
        for (std::size_t i = 0; i < trajetos.size(); ++i)
        {
            trajetos[i].wait = 0.2f * static_cast<float>(i) / static_cast<float>(trajetos.size());
        }
    }

    void avancar(const Vec3& alvoAnda = {})
    {
        alvo = alvo + walk(standing(alvo, 1.8f, kRaio), alvoAnda - Vec3{ 0.0f, 1.0f, 0.0f }, kDt, caixas, 0.35f).displacement;
        const auto           lugares = surround(mapa, alvo, pes, ajuste);
        std::vector<Crowded> todos;
        for (std::size_t i = 0; i < pes.size(); ++i)
        {
            trajetos[i].tick(kDt);
            Vec3 anda = {};
            if (const auto mira = trajetos[i].aim(mapa, pes[i], lugares[i]))
            {
                const Vec3  para = { mira->x - pes[i].x, 0.0f, mira->z - pes[i].z };
                const float falta = length(para);
                anda = para * (std::min(passo, falta / kDt) / falta);
            }
            pes[i] = pes[i] + walk(standing(pes[i], 1.8f, kRaio), anda - Vec3{ 0.0f, 1.0f, 0.0f }, kDt, caixas, 0.35f).displacement;
            todos.push_back({ .feet = pes[i], .radius = kRaio, .going = anda });
        }
        todos.push_back({ .feet = alvo, .radius = kRaio, .gives = 0.0f });
        separate(todos, { caixas });
        for (std::size_t i = 0; i < pes.size(); ++i)
        {
            pes[i] = todos[i].feet;
        }
    }
};

const Aabb kChao = { { -15.0f, -0.5f, -15.0f }, { 15.0f, 0.0f, 15.0f } };

/// Todos num canto, lado a lado.
std::vector<Vec3> fila(const int quantos)
{
    std::vector<Vec3> onde;
    for (int i = 0; i < quantos; ++i)
    {
        onde.push_back({ -8.0f - 0.9f * static_cast<float>(i / 4), 0.0f, 0.9f * static_cast<float>(i % 4) });
    }
    return onde;
}

} // namespace

TEST(SurroundTest, UmSoVaiDireto)
{
    const NavMap mapa{ std::vector{ kChao }, {} };
    const auto   onde = surround(mapa, {}, std::vector<Vec3>{ { 6.0f, 0.0f, 0.0f } });
    ASSERT_EQ(onde.size(), 1u);
    EXPECT_NEAR(onde[0].x, 1.6f, 1e-3f);
    EXPECT_NEAR(onde[0].z, 0.0f, 1e-3f);
}

TEST(SurroundTest, OitoFechamOCirculoEmVoltaDeQuemEstaParado)
{
    Luta luta{ { kChao }, fila(8) };
    for (int i = 0; i < 60 * 8; ++i)
    {
        luta.avancar();
    }
    EXPECT_GT(arco(luta.alvo, luta.pes), 290.0f); // iguais, seriam 315
    for (const Vec3& p: luta.pes)
    {
        EXPECT_NEAR(noPlano(p, luta.alvo), 1.6f, 0.25f);
    }
}

TEST(SurroundTest, ParadosEmVoltaNinguemFicaDancando)
{
    Luta luta{ { kChao }, fila(8) };
    for (int i = 0; i < 60 * 12; ++i)
    {
        luta.avancar();
    }
    const auto antes = luta.pes;
    float      andou = 0.0f;
    for (int i = 0; i < 60 * 3; ++i)
    {
        const auto agora = luta.pes;
        luta.avancar();
        for (std::size_t k = 0; k < agora.size(); ++k)
        {
            andou = std::max(andou, noPlano(agora[k], luta.pes[k]) / kDt);
        }
    }
    EXPECT_LT(andou, 0.05f);
    for (std::size_t k = 0; k < antes.size(); ++k)
    {
        EXPECT_LT(noPlano(antes[k], luta.pes[k]), 0.05f);
    }
}

TEST(SurroundTest, OitoCercamQuemAnda)
{
    Luta  luta{ { kChao }, fila(8) };
    float soma = 0.0f;
    int   quantos = 0;
    for (int i = 0; i < 60 * 30; ++i)
    {
        const float t = static_cast<float>(i) * kDt * 0.25f;
        luta.avancar({ 1.5f * std::cos(t), 0.0f, 1.5f * std::sin(t) }); // numa roda de 6 m de raio, na metade do passo deles
        if (i > 60 * 6)
        {
            soma += arco(luta.alvo, luta.pes);
            ++quantos;
        }
    }
    EXPECT_GT(soma / static_cast<float>(quantos), 180.0f);
}

TEST(SurroundTest, ComAParedeAoLadoDividemOQueSobra)
{
    // O alvo encostado numa parede longa: so ha meio circulo.
    const Aabb parede = { { -15.0f, 0.0f, 0.5f }, { 15.0f, 3.0f, 1.0f } };
    std::vector<Vec3> onde = fila(5);
    for (Vec3& p: onde)
    {
        p.z -= 5.0f;
    }
    Luta luta{ { kChao, parede }, onde };
    for (int i = 0; i < 60 * 10; ++i)
    {
        luta.avancar();
    }
    for (const Vec3& p: luta.pes)
    {
        EXPECT_LT(p.z, 0.15f);
        EXPECT_LT(noPlano(p, luta.alvo), 2.2f);
    }
    EXPECT_GT(arco(luta.alvo, luta.pes), 120.0f);
}

TEST(SurroundTest, UmaParedeNoMeioDaVoltaEOFimDela)
{
    // Dois do mesmo lado, e um muro que sai do alvo: a volta do segundo acaba nele, e nao do outro lado.
    const Aabb   muro = { { 0.6f, 0.0f, 0.9f }, { 5.0f, 3.0f, 1.1f } };
    const NavMap mapa{ std::vector{ kChao, muro }, {} };
    const auto   onde = surround(mapa, {}, std::vector<Vec3>{ { 1.6f, 0.0f, 0.0f }, { 1.5f, 0.0f, -0.5f } }, { .turn = 2.0f });
    EXPECT_GT(onde[0].x, 1.0f);
    EXPECT_LT(onde[0].z, 0.55f); // o muro mais o raio do corpo
    EXPECT_LT(onde[1].x, 0.2f);  // o outro lado esta livre, e ele vai longe
}

TEST(SurroundTest, NinguemRecebeLugarNoArNemForaDoMapa)
{
    // Uma mesa de 2 por 2, com o alvo na beirada.
    const NavMap mapa{ std::vector<Aabb>{ { { -4.0f, 0.0f, -4.0f }, { 1.0f, 2.0f, 4.0f } } }, {} };
    const Vec3   alvo = { 0.8f, 2.0f, 0.0f };
    std::vector<Vec3> corpos;
    for (int i = 0; i < 9; ++i)
    {
        corpos.push_back({ -2.0f + 0.1f * static_cast<float>(i), 2.0f, 1.5f * std::sin(static_cast<float>(i)) });
    }
    for (const Vec3& p: surround(mapa, alvo, corpos))
    {
        EXPECT_NE(mapa.nearest(p), NavMap::kNone);
        EXPECT_LE(p.x, 1.2f);
        EXPECT_NEAR(p.y, 2.0f, 1e-3f);
    }
}

TEST(SurroundTest, QuemNaoCabeEsperaNaSegundaRoda)
{
    Luta luta{ { kChao }, fila(20) };
    for (int i = 0; i < 60 * 15; ++i)
    {
        luta.avancar();
    }
    const auto perto = std::ranges::count_if(luta.pes, [&](const Vec3& p) { return noPlano(p, luta.alvo) < 2.0f; });
    EXPECT_GE(perto, 9);
    EXPECT_LE(perto, 11); // 2 pi 1,6 / 0,9
    for (const Vec3& p: luta.pes)
    {
        EXPECT_LT(noPlano(p, luta.alvo), 3.2f);
    }
}

TEST(SurroundTest, ComOAlvoForaDoMapaVaoDireto)
{
    const NavMap mapa{ std::vector{ kChao }, {} };
    const Vec3   noAr = { 0.0f, 5.0f, 0.0f };
    const auto   onde = surround(mapa, noAr, std::vector<Vec3>{ { 3.0f, 0.0f, 0.0f }, { -3.0f, 0.0f, 0.0f } });
    EXPECT_EQ(onde[0].y, 5.0f);
    EXPECT_EQ(onde[1].x, 0.0f);
    EXPECT_TRUE(surround(mapa, {}, {}).empty());
}

TEST(SurroundTest, ARetaParaNoQueBarra)
{
    const Aabb   parede = { { 2.0f, 0.0f, -3.0f }, { 2.5f, 3.0f, 3.0f } };
    const NavMap mapa{ std::vector{ kChao, parede }, {} };
    const NavMap mapaDeLado{ std::vector{ kChao, Aabb{ { -3.0f, 0.0f, 2.0f }, { 3.0f, 3.0f, 2.5f } } }, {} };
    const auto   livre = mapa.straight({ 0.0f, 0.0f, 0.0f }, { -3.0f, 0.0f, 1.0f });
    ASSERT_TRUE(livre);
    EXPECT_EQ(livre->x, -3.0f);
    EXPECT_EQ(livre->z, 1.0f);
    // Em cima da divisa das celulas, de qualquer lado.
    for (const float z: { -0.2f, -0.1f, 0.1f, 0.2f })
    {
        EXPECT_LT(mapa.straight({ 0.0f, 0.0f, z }, { 5.0f, 0.0f, z })->x, 1.61f) << z;
        EXPECT_LT(mapaDeLado.straight({ z, 0.0f, 0.0f }, { z, 0.0f, 5.0f })->z, 1.61f) << z;
    }
    const auto barrada = mapa.straight({ 0.0f, 0.0f, 0.0f }, { 5.0f, 0.0f, 0.0f });
    ASSERT_TRUE(barrada);
    EXPECT_LT(barrada->x, 1.61f);
    EXPECT_GT(barrada->x, 1.2f);
    EXPECT_FALSE(mapa.straight({ 0.0f, 9.0f, 0.0f }, {}));
    const auto fora = mapa.straight({ 14.0f, 0.0f, 0.0f }, { 40.0f, 0.0f, 0.0f });
    ASSERT_TRUE(fora);
    EXPECT_LT(fora->x, 15.3f);
}
