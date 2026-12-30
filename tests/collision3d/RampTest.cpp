#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

#include <cengine/collision3d/Contact.hpp>
#include <cengine/collision3d/Walk.hpp>

// Rampa e um bloco girado em que se anda.

namespace {

using namespace cengine::collision3d;
using namespace cengine::math3d;

constexpr float kGrau = 0.0174532925f;
constexpr float kDt = 1.0f / 60.0f;
constexpr float kRaio = 0.4f;
constexpr float kAltura = 1.8f;
constexpr float kDegrau = 0.35f;
constexpr Vec3  kY = { 0.0f, 1.0f, 0.0f };

const std::vector<Aabb> kChao = { { { -20.0f, -1.0f, -20.0f }, { 20.0f, 0.0f, 20.0f } } };

/// Uma tabua que sobe para +Z, girada de `para` graus em volta de Y. A face de cima passa por
/// `pe`, que fica no meio da borda de baixo.
Obb rampa(const Vec3& pe, const float graus, const float comprimento, const float largura, const float para = 0.0f)
{
    const Quat     q = fromAxisAngle(kY, para * kGrau) * fromAxisAngle({ 1.0f, 0.0f, 0.0f }, -graus * kGrau);
    constexpr float kGrossa = 0.5f;
    return { pe + rotate(q, { 0.0f, -kGrossa, comprimento * 0.5f }), { largura * 0.5f, kGrossa, comprimento * 0.5f }, q };
}

/// Quanto os pes ficam acima da rampa, medido no eixo do corpo: a ponta redonda se apoia
/// antes dele.
float folga(const float graus) { return kRaio * (1.0f / std::cos(graus * kGrau) - 1.0f); }

struct Corpo
{
    Vec3  pes = {};
    float queda = 0.0f;
    bool  noChao = false;

    Vec3 andar(const Vec3& v, const Solids& lugar, const float degrau = kDegrau, const float limite = 45.0f * kGrau)
    {
        queda -= 20.0f * kDt;
        const Walk w = walk(standing(pes, kAltura, kRaio), { v.x, queda, v.z }, kDt, lugar, degrau, limite);
        pes = pes + w.displacement;
        queda = w.verticalVelocity;
        noChao = w.grounded;
        subiuDegrau = w.stepped;
        return w.displacement;
    }

    float subiuDegrau = 0.0f;

    [[nodiscard]] float invasao(const Solids& lugar) const
    {
        float      pior = 0.0f;
        const auto ver = [&](const auto& blocos) {
            for (const auto& b: blocos)
            {
                const auto c = contact(standing(pes, kAltura, kRaio), b);
                pior = std::max(pior, c ? c->depth : 0.0f);
            }
        };
        ver(lugar.boxes);
        ver(lugar.turned);
        return pior;
    }
};

} // namespace

TEST(RampTest, SobeEDesceNaVelocidadeDoPlanoSemSairDaRampa)
{
    for (const float graus: { 5.0f, 15.0f, 30.0f, 44.0f, 45.0f })
    {
        for (const float degrau: { 0.0f, kDegrau })
        {
            for (const float para: { 0.0f, 37.0f, 90.0f, 200.0f })
            {
                const std::vector<Obb> uma = { rampa({ 0.0f, 0.0f, 0.0f }, graus, 10.0f, 4.0f, para) };
                const Solids           lugar = { kChao, uma };
                const Vec3             cima = rotate(fromAxisAngle(kY, para * kGrau), { 0.0f, 0.0f, 1.0f });
                const float            tangente = std::tan(graus * kGrau);
                Corpo                  c{ .pes = cima * -1.0f };
                for (const float sentido: { 1.0f, -1.0f })
                {
                    for (int i = 0; i < 90; ++i) // 6 m
                    {
                        const Vec3 d = c.andar(cima * (4.0f * sentido), lugar, degrau);
                        ASSERT_TRUE(c.noChao) << graus << " graus, passo " << i;
                        ASSERT_NEAR(dot(d, cima), 4.0f * kDt * sentido, 1e-3f) << graus << " graus, passo " << i;
                        ASSERT_LE(std::fabs(d.y), 4.0f * kDt * tangente + 2e-3f) << graus << " graus, passo " << i; // sem salto
                        ASSERT_LT(c.invasao(lugar), 2e-3f);
                        const float ao = dot(c.pes, cima);
                        if (ao > 1.0f)
                        {
                            ASSERT_EQ(c.subiuDegrau, 0.0f); // o desenho nao atrasa numa rampa
                            ASSERT_NEAR(c.pes.y, ao * tangente + folga(graus), 2e-3f) << graus << " graus";
                        }
                    }
                }
                EXPECT_NEAR(c.pes.y, 0.0f, 1e-3f);
            }
        }
    }
}

TEST(RampTest, ParadoNaRampaNaoSeMexe)
{
    for (const float graus: { 10.0f, 30.0f, 45.0f })
    {
        const std::vector<Obb> uma = { rampa({}, graus, 10.0f, 4.0f, 25.0f) };
        const Solids           lugar = { kChao, uma };
        Corpo                  c{ .pes = rotate(fromAxisAngle(kY, 25.0f * kGrau), { 0.3f, 6.0f, 3.0f }) }; // cai nela
        for (int i = 0; i < 120; ++i)
        {
            c.andar({}, lugar);
        }
        const Vec3 aqui = c.pes;
        EXPECT_GT(aqui.y, 0.3f);
        for (int i = 0; i < 1200; ++i)
        {
            c.andar({}, lugar);
            ASSERT_TRUE(c.noChao);
        }
        EXPECT_LT(length(c.pes - aqui), 1e-3f) << graus;
    }
}

TEST(RampTest, MaisInclinadaQueOLimiteEParede)
{
    for (const float graus: { 47.0f, 60.0f, 80.0f })
    {
        const std::vector<Obb> uma = { rampa({ 0.0f, 0.0f, 0.0f }, graus, 6.0f, 6.0f) };
        const Solids           lugar = { kChao, uma };
        Corpo                  c{ .pes = { 0.0f, 0.0f, -2.0f } };
        for (int i = 0; i < 180; ++i)
        {
            c.andar({ 1.0f, 0.0f, 4.0f }, lugar);
            ASSERT_NEAR(c.pes.y, 0.0f, 1e-3f) << graus;
        }
        EXPECT_GT(c.pes.x, 2.5f) << graus; // desliza ao longo dela
        // Com outro limite, a mesma rampa se sobe.
        Corpo outro{ .pes = { 0.0f, 0.0f, -2.0f } };
        for (int i = 0; i < 60; ++i)
        {
            outro.andar({ 0.0f, 0.0f, 3.0f }, lugar, kDegrau, (graus + 1.0f) * kGrau);
        }
        EXPECT_GT(outro.pes.y, 0.5f) << graus;
    }
}

TEST(RampTest, QuemCaiNaIngremeEscorregaAteOChao)
{
    const std::vector<Obb> uma = { rampa({ 0.0f, 0.0f, 0.0f }, 60.0f, 6.0f, 6.0f) };
    const Solids           lugar = { kChao, uma };
    Corpo                  c{ .pes = { 0.0f, 6.0f, 1.5f } };
    int                    passos = 0;
    while (!c.noChao && passos < 300)
    {
        c.andar({}, lugar);
        ASSERT_LT(c.invasao(lugar), 2e-3f);
        ++passos;
    }
    EXPECT_LT(passos, 120);
    EXPECT_NEAR(c.pes.y, 0.0f, 1e-3f);
    EXPECT_LT(c.pes.z, 0.0f);
}

// Pe, rampa, patamar de caixa reta no alto, e de volta: a altura nunca da um salto maior que
// o da propria inclinacao.
TEST(RampTest, DoChaoAoPatamarEDeVoltaSemTranco)
{
    for (const float graus: { 12.0f, 25.0f, 40.0f })
    for (const float degrau: { 0.0f, kDegrau })
    {
        const float       comprimento = 2.0f / std::sin(graus * kGrau);
        const float       fim = comprimento * std::cos(graus * kGrau);
        std::vector<Aabb> retas = kChao;
        retas.push_back({ { -3.0f, 0.0f, fim }, { 3.0f, 2.0f, fim + 5.0f } });
        const std::vector<Obb> uma = { rampa({}, graus, comprimento, 3.0f) };
        const Solids           lugar = { retas, uma };
        Corpo                  c{ .pes = { 0.4f, 0.0f, -1.5f } };
        for (const float sentido: { 1.0f, -1.0f })
        {
            float maior = 0.0f;
            for (int i = 0; i < static_cast<int>((fim + 4.0f) / (3.0f * kDt)); ++i)
            {
                const Vec3 d = c.andar({ 0.0f, 0.0f, 3.0f * sentido }, lugar, degrau);
                ASSERT_TRUE(c.noChao) << graus << " graus, degrau " << degrau;
                ASSERT_LT(c.invasao(lugar), 2e-3f);
                maior = std::max(maior, std::fabs(d.y));
            }
            EXPECT_LT(maior, 3.0f * kDt * std::tan(graus * kGrau) + 2e-3f) << graus << " graus, degrau " << degrau;
            EXPECT_NEAR(c.pes.y, sentido > 0.0f ? 2.0f : 0.0f, 1e-3f) << graus << " graus, degrau " << degrau;
        }
    }
}

// Apoiado pela ponta redonda na quina de uma caixa reta, com o topo dela acima dos pes: e
// como se chega quando a rampa acaba ao lado dela.
TEST(RampTest, DaRampaParaAQuinaDeUmaCaixaContinuaNoChao)
{
    std::vector<Aabb> retas = kChao;
    retas.push_back({ { 0.0f, 0.0f, -3.0f }, { 3.0f, 1.0f, 3.0f } });
    const std::vector<Obb> longe = { rampa({ -10.0f, 0.0f, 0.0f }, 30.0f, 2.0f, 2.0f) };
    const Solids           lugar = { retas, longe };
    const float            fora = 0.15f;
    Corpo                  c{ .pes = { -fora, 1.0f - kRaio + std::sqrt(kRaio * kRaio - fora * fora), 0.0f } };
    c.andar({}, lugar);
    EXPECT_TRUE(c.noChao);
    for (int i = 0; i < 30; ++i)
    {
        c.andar({ 2.0f, 0.0f, 0.0f }, lugar);
        ASSERT_TRUE(c.noChao) << i;
    }
    EXPECT_NEAR(c.pes.y, 1.0f, 1e-4f);
}

TEST(RampTest, SobeEscadaGiradaEDaRampaParaODegrau)
{
    // Uma escada inteira girada de 30 graus, e dela uma rampa.
    const Quat       q = fromAxisAngle(kY, 30.0f * kGrau);
    std::vector<Obb> blocos;
    for (int i = 0; i < 6; ++i)
    {
        const float alto = 0.25f * static_cast<float>(i + 1);
        blocos.push_back({ rotate(q, { 0.0f, alto * 0.5f, 0.5f * static_cast<float>(i) + 0.25f }), { 1.5f, alto * 0.5f, 0.25f }, q });
    }
    const Vec3   cima = rotate(q, { 0.0f, 0.0f, 1.0f });
    const Solids lugar = { kChao, blocos };
    Corpo        c{ .pes = cima * -1.5f };
    float        maisAlto = 0.0f;
    float        degraus = 0.0f;
    for (int i = 0; i < 80 && dot(c.pes, cima) < 2.8f; ++i)
    {
        c.andar(cima * 4.0f, lugar);
        ASSERT_TRUE(c.noChao) << "passo " << i;
        maisAlto = std::max(maisAlto, c.pes.y);
        degraus += c.subiuDegrau;
    }
    EXPECT_GT(degraus, 0.4f); // a parte brusca de cada um
    EXPECT_NEAR(maisAlto, 1.5f, 0.02f);

    Corpo sem{ .pes = cima * -1.5f };
    for (int i = 0; i < 80; ++i)
    {
        sem.andar(cima * 4.0f, lugar, 0.0f);
    }
    EXPECT_NEAR(sem.pes.y, 0.0f, 1e-3f); // sem degrau, e parede
}

TEST(RampTest, BateACabecaNumaLajeInclinada)
{
    const std::vector<Obb> laje = { { { 0.0f, 3.0f, 0.0f }, { 3.0f, 0.1f, 3.0f }, fromAxisAngle({ 0.0f, 0.0f, 1.0f }, 10.0f * kGrau) } };
    const Solids           lugar = { kChao, laje };
    const Walk             w = walk(standing({}, kAltura, kRaio), { 0.0f, 300.0f, 0.0f }, 1.0f / 60.0f, lugar);
    EXPECT_EQ(w.verticalVelocity, 0.0f);
    EXPECT_FALSE(w.grounded);
    EXPECT_GT(w.displacement.y, 0.9f);
    EXPECT_LT(w.displacement.y, 1.1f);
}

// Rampas de toda inclinacao, em qualquer direcao, umas sobre as outras e encostadas em caixas
// retas. Ninguem entra em nada, ninguem atravessa o chao, e quem diz estar no chao esta.
TEST(RampTest, PasseioPorRampasSorteadas)
{
    std::mt19937 gerador{ 11 };
    const auto   entre = [&](const float a, const float b) { return std::uniform_real_distribution<float>(a, b)(gerador); };
    int          noAlto = 0;
    int          noAr = 0;
    int          passos = 0;
    for (int mundo = 0; mundo < 60; ++mundo)
    {
        std::vector<Aabb> retas = kChao;
        std::vector<Obb>  tortas;
        for (int i = 0; i < 12; ++i)
        {
            tortas.push_back(rampa({ entre(-6.0f, 6.0f), 0.0f, entre(-6.0f, 6.0f) }, entre(5.0f, 60.0f), entre(2.0f, 7.0f),
                                   entre(1.0f, 4.0f), entre(0.0f, 360.0f)));
            const Vec3 onde = { entre(-7.0f, 7.0f), 0.0f, entre(-7.0f, 7.0f) };
            retas.push_back({ onde, onde + Vec3{ entre(0.5f, 3.0f), entre(0.1f, 1.5f), entre(0.5f, 3.0f) } });
        }
        const Solids lugar = { retas, tortas };
        const float  degrau = mundo % 2 == 0 ? kDegrau : 0.0f;
        Corpo        c{ .pes = { 0.0f, 9.0f, 0.0f } };
        Vec3         rumo = {};
        int          noArParado = 0;
        for (int i = 0; i < 900; ++i)
        {
            if (i % 45 == 0)
            {
                const float a = entre(0.0f, 6.28f);
                rumo = Vec3{ std::sin(a), 0.0f, std::cos(a) } * entre(1.0f, 8.0f);
                if (std::fabs(c.pes.x) > 7.0f || std::fabs(c.pes.z) > 7.0f)
                {
                    rumo = normalized({ -c.pes.x, 0.0f, -c.pes.z }) * 6.0f;
                }
            }
            const bool antes = c.noChao;
            const Vec3 d = c.andar(rumo, lugar, degrau);
            ASSERT_LT(c.invasao(lugar), 5e-3f) << "mundo " << mundo << ", passo " << i;
            ASSERT_GT(c.pes.y, -5e-3f) << "mundo " << mundo << ", passo " << i;
            // Quem nao esta no chao esta caindo, e nao apoiado sem saber.
            noArParado = !c.noChao && std::fabs(d.y) < 1e-5f ? noArParado + 1 : 0;
            ASSERT_LT(noArParado, 3) << "mundo " << mundo << ", passo " << i;
            if (antes && c.noChao)
            {
                // Um passo sobe no maximo a rampa de 45 graus, ou um degrau por quarto de raio.
                const float anda = length(rumo) * kDt;
                const float vezes = std::ceil(anda / (kRaio * 0.25f));
                ASSERT_LE(std::fabs(d.y), std::max(anda * 1.05f, vezes * degrau) + 0.02f) << "mundo " << mundo << ", passo " << i;
            }
            if (c.noChao && i % 45 == 44)
            {
                // Quem para em qualquer lugar fica parado.
                Corpo parado = c;
                for (int j = 0; j < 10; ++j) // para assentar
                {
                    parado.andar({}, lugar, degrau);
                }
                const Vec3 aqui = parado.pes;
                for (int j = 0; j < 20; ++j)
                {
                    parado.andar({}, lugar, degrau);
                }
                ASSERT_LT(length(parado.pes - aqui), 2e-3f) << "mundo " << mundo << ", passo " << i;
                ASSERT_TRUE(parado.noChao) << "mundo " << mundo << ", passo " << i;
            }
            noAlto += c.noChao && c.pes.y > 0.3f;
            noAr += !c.noChao;
            ++passos;
        }
    }
    EXPECT_GT(noAlto, passos / 10) << noAr; // subiu de verdade
    EXPECT_LT(noAr, passos / 4);
}
