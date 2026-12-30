#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <random>
#include <vector>

#include <cengine/collision3d/Carry.hpp>
#include <cengine/collision3d/Contact.hpp>
#include <cengine/collision3d/Terrain.hpp>
#include <cengine/collision3d/Walk.hpp>

// Andar no terreno. As reguas: plano, ele da o mesmo que um bloco; inclinado, o mesmo que a rampa,
// que ja sao conferidas; e em morros sorteados os pes nem saem do chao nem entram nele.

namespace {

using namespace cengine::collision3d;
using namespace cengine::math3d;

constexpr float kGrau = 0.0174532925f;
constexpr float kDt = 1.0f / 60.0f;
constexpr float kRaio = 0.4f;
constexpr float kAltura = 1.8f;
constexpr float kDegrau = 0.35f;

/// Uma grade quadrada de `lado` metros em volta da origem.
struct Chao
{
    std::vector<float> alturas;
    int                pontos;
    float              casa;
    float              lado;

    Chao(const float lado_, const float casa_, const std::function<float(float, float)>& altura)
        : pontos(static_cast<int>(std::lround(lado_ / casa_)) + 1), casa(casa_), lado(lado_)
    {
        for (int j = 0; j < pontos; ++j)
        {
            for (int i = 0; i < pontos; ++i)
            {
                alturas.push_back(altura(static_cast<float>(i) * casa - lado / 2, static_cast<float>(j) * casa - lado / 2));
            }
        }
    }
    [[nodiscard]] Terrain terreno() const { return { alturas, pontos, pontos, casa, { -lado / 2, 0.0f, -lado / 2 } }; }
    [[nodiscard]] Solids  so() const { return { std::vector<Aabb>{}, {}, terreno() }; }
};

struct Corpo
{
    Vec3  pes = {};
    float queda = 0.0f;
    bool  noChao = false;
    float subiuDegrau = 0.0f;

    Vec3 andar(const Vec3& v, const Solids& lugar, const float degrau = kDegrau)
    {
        queda -= 20.0f * kDt;
        const Walk w = walk(forma(), { v.x, queda, v.z }, kDt, lugar, degrau);
        pes = pes + w.displacement;
        queda = w.verticalVelocity;
        noChao = w.grounded;
        subiuDegrau = w.stepped;
        return w.displacement;
    }
    [[nodiscard]] Capsule forma() const { return standing(pes, kAltura, kRaio); }
    [[nodiscard]] float   invasao(const Solids& lugar) const
    {
        const auto t = contact(forma(), lugar.terrain);
        float      pior = t ? t->depth : 0.0f;
        for (const Aabb& b: lugar.boxes)
        {
            const auto c = contact(forma(), b);
            pior = std::max(pior, c ? c->depth : 0.0f);
        }
        for (const Obb& b: lugar.turned)
        {
            const auto c = contact(forma(), b);
            pior = std::max(pior, c ? c->depth : 0.0f);
        }
        return pior;
    }
};

struct Sorteio
{
    std::mt19937 gerador{ 5 };
    float        entre(const float a, const float b) { return std::uniform_real_distribution<float>(a, b)(gerador); }
    Vec3         rumo(const float a, const float b)
    {
        const float para = entre(0.0f, 6.2832f);
        return Vec3{ std::sin(para), 0.0f, std::cos(para) } * entre(a, b);
    }
};

/// Um rumo novo a cada 40 passos, e para dentro perto da beirada.
Vec3 passear(Sorteio& s, const Corpo& c, const int passo, const Vec3& rumo, const float longe, const float rapido)
{
    if (std::max(std::fabs(c.pes.x), std::fabs(c.pes.z)) > longe)
    {
        return normalized({ -c.pes.x, 0.0f, -c.pes.z }) * rapido;
    }
    return passo % 40 == 0 ? s.rumo(0.5f, rapido) : rumo;
}

} // namespace

TEST(TerrainWalkTest, PlanoEComoUmBloco)
{
    const Chao              chao(24.0f, 0.5f, [](float, float) { return 0.0f; });
    std::vector<Aabb>       blocos;
    Sorteio                 s;
    for (int i = 0; i < 25; ++i)
    {
        const Vec3 onde = { s.entre(-9.0f, 9.0f), 0.0f, s.entre(-9.0f, 9.0f) };
        blocos.push_back({ onde - Vec3{ 0.0f, 0.5f, 0.0f }, onde + Vec3{ s.entre(0.3f, 3.0f), s.entre(0.1f, 1.2f), s.entre(0.3f, 3.0f) } });
    }
    // O chao de comparar e um `Obb`, e nao uma `Aabb`: o terreno segue a regra da rampa, que ao
    // pe de um degrau sobe por ele aos poucos.
    const std::vector<Obb> piso = { { { 0.0f, -1.0f, 0.0f }, { 12.0f, 1.0f, 12.0f }, {} } };
    const Solids           a = { blocos, {}, chao.terreno() };
    const Solids           b = { blocos, piso };
    Corpo                  c{ .pes = { 0.0f, 3.0f, 0.0f } };
    Vec3                   rumo = {};
    for (int i = 0; i < 6000; ++i)
    {
        rumo = passear(s, c, i, rumo, 10.0f, 7.0f);
        Corpo outro = c;
        c.andar(rumo, a);
        outro.andar(rumo, b);
        ASSERT_LT(length(c.pes - outro.pes), 1e-4f) << i;
        ASSERT_EQ(c.noChao, outro.noChao) << i;
        ASSERT_NEAR(c.subiuDegrau, outro.subiuDegrau, 1e-4f) << i;
    }
}

TEST(TerrainWalkTest, InclinadoEComoARampa)
{
    Sorteio s;
    for (const float graus: { 5.0f, 20.0f, 35.0f, 44.0f, 47.0f, 60.0f })
    {
        for (const float para: { 0.0f, 30.0f, 45.0f, 160.0f })
        {
            for (const float casa: { 0.25f, 1.0f, 2.0f })
            {
                const Quat  q = fromAxisAngle({ 0.0f, 1.0f, 0.0f }, para * kGrau) * fromAxisAngle({ 1.0f, 0.0f, 0.0f }, -graus * kGrau);
                const Vec3  n = rotate(q, { 0.0f, 1.0f, 0.0f });
                const Chao  chao(16.0f, casa, [&](const float x, const float z) { return -(x * n.x + z * n.z) / n.y; });
                const std::vector<Obb>  tabua = { { n * -1.0f, { 60.0f, 1.0f, 60.0f }, q } };
                const std::vector<Aabb> nada;
                Corpo                   c{ .pes = { 0.0f, 0.5f, 0.0f } };
                Vec3                    rumo = {};
                for (int i = 0; i < 400; ++i)
                {
                    rumo = passear(s, c, i, rumo, 5.0f, 6.0f);
                    if (std::max(std::fabs(c.pes.x), std::fabs(c.pes.z)) > 7.0f)
                    {
                        c = { .pes = { 0.0f, 0.5f, 0.0f } }; // na ingreme ele escorrega para fora
                    }
                    Corpo outro = c;
                    c.andar(rumo, chao.so());
                    outro.andar(rumo, Solids{ nada, tabua });
                    ASSERT_LT(length(c.pes - outro.pes), 2e-3f) << graus << " graus, para " << para << ", casa " << casa << ", passo " << i;
                    ASSERT_EQ(c.noChao, outro.noChao) << graus << " graus, para " << para << ", casa " << casa << ", passo " << i;
                    ASSERT_EQ(c.subiuDegrau, 0.0f);
                }
            }
        }
    }
}

// Morros em que tudo se anda: anda-se neles como no plano, visto de cima, e o chao nunca falta.
TEST(TerrainWalkTest, NoMorroOsPesNaoSaemDoChaoNemEntramNele)
{
    Sorteio s;
    for (int mundo = 0; mundo < 40; ++mundo)
    {
        const float casa = std::vector<float>{ 0.3f, 1.0f, 2.5f }[static_cast<std::size_t>(mundo % 3)];
        // Vizinhos diferem em ate 0,35 da casa: nos dois eixos juntos, uns 44 graus.
        const Chao   chao(20.0f, casa, [&](float, float) { return s.entre(0.0f, casa * 0.34f); });
        const Solids lugar = chao.so();
        const float  degrau = mundo % 2 ? 0.0f : kDegrau;
        Corpo        c{ .pes = { 0.0f, 1.5f, 0.0f } };
        for (int i = 0; i < 60; ++i)
        {
            c.andar({}, lugar, degrau);
        }
        Vec3 rumo = {};
        for (int i = 0; i < 1200; ++i)
        {
            rumo = passear(s, c, i, rumo, 8.0f, 9.0f);
            const Vec3 d = c.andar(rumo, lugar, degrau);
            ASSERT_TRUE(c.noChao) << mundo << " " << i;
            ASSERT_LT(length(Vec3{ d.x, 0.0f, d.z } - rumo * kDt), 1e-4f) << mundo << " " << i;
            ASSERT_LE(std::fabs(d.y), length(rumo) * kDt * 1.05f + 1e-4f) << mundo << " " << i; // sem tranco
            ASSERT_LT(c.invasao(lugar), 1e-3f) << mundo << " " << i;
            const Capsule um = standing(c.pes - Vec3{ 0.0f, 2e-3f, 0.0f }, kAltura, kRaio);
            ASSERT_TRUE(contact(um, lugar.terrain)) << mundo << " " << i; // encostado, e nao flutuando
            ASSERT_EQ(c.subiuDegrau, 0.0f);
        }
        // Quem para fica parado.
        const Vec3 aqui = c.pes;
        for (int i = 0; i < 60; ++i)
        {
            c.andar({}, lugar, degrau);
        }
        ASSERT_LT(length(c.pes - aqui), 1e-4f) << mundo;
    }
}

// Morros com paredoes, blocos e tabuas por cima. Ninguem entra em nada, atravessa, nem trava no ar.
TEST(TerrainWalkTest, PasseioPorMorrosIngremes)
{
    Sorteio s;
    int     noAr = 0;
    int     noAlto = 0;
    for (int mundo = 0; mundo < 60; ++mundo)
    {
        const float       casa = std::vector<float>{ 0.35f, 1.0f, 2.0f }[static_cast<std::size_t>(mundo % 3)];
        const float       alto = s.entre(0.4f, 2.0f) * casa;
        const Chao        chao(20.0f, casa, [&](float, float) { return s.entre(0.0f, alto); });
        std::vector<Aabb> retas;
        std::vector<Obb>  tortas;
        for (int i = 0; i < 8 && mundo % 2; ++i)
        {
            const Vec3 onde = { s.entre(-8.0f, 8.0f), -1.0f, s.entre(-8.0f, 8.0f) };
            retas.push_back({ onde, onde + Vec3{ s.entre(0.5f, 3.0f), s.entre(1.2f, 3.0f), s.entre(0.5f, 3.0f) } });
            tortas.push_back({ { s.entre(-8.0f, 8.0f), s.entre(0.0f, 1.0f), s.entre(-8.0f, 8.0f) },
                               { 1.0f, 0.2f, 2.0f },
                               fromAxisAngle({ s.entre(-1.0f, 1.0f), s.entre(-1.0f, 1.0f), s.entre(0.1f, 1.0f) }, s.entre(0.0f, 0.7f)) });
        }
        const Solids lugar = { retas, tortas, chao.terreno() };
        const float  degrau = mundo % 4 < 2 ? 0.0f : kDegrau;
        Corpo        c{ .pes = { 0.0f, 7.0f, 0.0f } };
        Vec3         rumo = {};
        int          travado = 0;
        for (int i = 0; i < 900; ++i)
        {
            rumo = passear(s, c, i, rumo, 7.5f, 8.0f);
            const Vec3 d = c.andar(rumo, lugar, degrau);
            ASSERT_LT(c.invasao(lugar), 5e-3f) << mundo << " " << i;
            const auto chaoAqui = heightAt(lugar.terrain, c.pes.x, c.pes.z);
            if (!chaoAqui)
            {
                c = { .pes = { 0.0f, 7.0f, 0.0f } }; // escorregou para fora da grade
                continue;
            }
            ASSERT_GT(c.pes.y, *chaoAqui - 1e-3f) << mundo << " " << i;
            travado = !c.noChao && std::fabs(d.y) < 1e-5f ? travado + 1 : 0;
            ASSERT_LT(travado, 4) << mundo << " " << i;
            noAr += !c.noChao;
            noAlto += c.noChao && c.pes.y > alto * 0.5f;
        }
    }
    EXPECT_GT(noAr, 1000);
    EXPECT_GT(noAlto, 1000);
}

TEST(TerrainWalkTest, QuemCaiNaIngremeEscorregaAteOPe)
{
    // Uma encosta de 63 graus ao longo de X, com um plano embaixo e outro em cima.
    for (const float casa: { 0.25f, 1.0f })
    {
        const Chao   chao(20.0f, casa, [](const float x, float) { return std::clamp(x * 2.0f, 0.0f, 6.0f); });
        const Solids lugar = chao.so();
        Corpo        c{ .pes = { 2.0f, 8.0f, 0.3f } };
        int          passos = 0;
        while (!c.noChao && passos < 300)
        {
            c.andar({}, lugar);
            ASSERT_LT(c.invasao(lugar), 2e-3f);
            ++passos;
        }
        EXPECT_LT(passos, 120) << casa;
        EXPECT_NEAR(c.pes.y, 0.0f, 0.02f) << casa;
        // E dali ela e parede: anda-se ao longo dela, sem subir.
        for (int i = 0; i < 90; ++i)
        {
            c.andar({ 4.0f, 0.0f, 1.0f }, lugar);
            ASSERT_LT(c.pes.y, 0.02f) << casa;
        }
        EXPECT_GT(c.pes.z, 1.5f) << casa;
        // Por cima, quem passa da beirada cai.
        Corpo la{ .pes = { 5.0f, 6.0f, 0.0f } };
        for (int i = 0; i < 120; ++i)
        {
            la.andar({ -4.0f, 0.0f, 0.0f }, lugar);
        }
        EXPECT_LT(la.pes.y, 0.02f) << casa;
    }
}

TEST(TerrainWalkTest, DoMorroParaAPonteAEscadaEDeVolta)
{
    // Um vale entre dois morros, com uma ponte rente aos dois, e no fundo dele uma escada que
    // sobe para um patamar.
    const Chao        chao(24.0f, 1.0f, [](const float x, float) { return std::min(2.0f, std::fabs(x) * 0.5f); });
    std::vector<Aabb> blocos = { { { -5.0f, 1.8f, -1.0f }, { 5.0f, 2.0f, 1.0f } } };
    for (int i = 0; i < 6; ++i)
    {
        const float z = 3.0f + 0.4f * static_cast<float>(i);
        blocos.push_back({ { -1.0f, -1.0f, z }, { 1.0f, 0.3f * static_cast<float>(i + 1), i == 5 ? z + 3.0f : z + 0.4f } });
    }
    const Solids lugar = { blocos, {}, chao.terreno() };

    Corpo ponte{ .pes = { -8.0f, 2.0f, 0.0f } };
    for (const float sentido: { 1.0f, -1.0f })
    {
        for (int i = 0; i < 240; ++i)
        {
            const Vec3 d = ponte.andar({ 4.0f * sentido, 0.0f, 0.0f }, lugar);
            ASSERT_TRUE(ponte.noChao) << i;
            ASSERT_LT(std::fabs(d.y), 0.01f) << i; // rente: nem se nota
            ASSERT_LT(ponte.invasao(lugar), 2e-3f) << i;
        }
        EXPECT_NEAR(ponte.pes.x, 8.0f * sentido, 0.05f);
    }

    Corpo escada{ .pes = { 0.0f, 0.1f, 1.5f } };
    for (int i = 0; i < 20; ++i)
    {
        escada.andar({}, lugar);
    }
    for (const float sentido: { 1.0f, -1.0f })
    {
        for (int i = 0; i < 80; ++i)
        {
            escada.andar({ 0.0f, 0.0f, 3.0f * sentido }, lugar);
            ASSERT_TRUE(escada.noChao) << i;
            ASSERT_LT(escada.invasao(lugar), 2e-3f) << i;
        }
        EXPECT_NEAR(escada.pes.y, sentido > 0.0f ? 1.8f : 0.05f, 0.1f);
    }
}

// O vale da arena, na ponta do penhasco, onde a pedra acaba na grama com 45,4 graus. O corpo andava ao
// longo dela e parava 5 mm no ar; perguntado sem gravidade, dizia que nao havia chao.
TEST(TerrainWalkTest, RenteAUmaFaceIngremeOsPesTerminamNoChao)
{
    constexpr float kAlturas[7][7] = {
        { 2.6f, 2.05f, 1.5f, 0.95f, 0.4f, -0.026f, 0.095f },          { 2.6f, 2.05f, 1.5f, 0.95f, 0.4f, -0.026f, 0.095f },
        { 2.6f, 2.05f, 1.5f, 0.95f, 0.4f, -0.02f, 0.074f },           { 2.6f, 2.05f, 1.5f, 0.95f, 0.4f, 0.002f, 0.024f },
        { -0.064f, -0.014f, 0.052f, 0.096f, 0.094f, 0.048f, -0.017f }, { -0.123f, -0.021f, 0.116f, 0.22f, 0.237f, 0.156f, 0.025f },
        { -0.118f, 0.001f, 0.18f, 0.353f, 0.443f, 0.395f, 0.23f },
    };
    const Chao chao(6.0f, 1.0f, [&](const float x, const float z) {
        return kAlturas[std::lround(z + 3.0f)][std::lround(x + 3.0f)];
    });
    int andou = 0;
    for (int k = 0; k < 48; ++k)
    {
        const float a = 7.5f * kGrau * static_cast<float>(k);
        Corpo       c{ .pes = { 0.0808f, 0.2549f, 0.9613f } };
        for (int i = 0; i < 20; ++i)
        {
            const Walk w = walk(c.forma(), Vec3{ std::sin(a), 0.0f, std::cos(a) } * 0.0333f, 1.0f, chao.so(), kDegrau);
            if (!w.grounded)
            {
                break;
            }
            c.pes = c.pes + w.displacement;
            ++andou;
            ASSERT_TRUE(walk(c.forma(), {}, 0.0f, chao.so(), kDegrau).grounded) << "rumo " << k << ", passo " << i;
        }
    }
    EXPECT_GT(andou, 900);
}

// O alto do penhasco do vale. Escorregando por ele, o corpo entrava 2,7 cm na quina por um passo: tocava a
// aresta a menos de um milimetro do ponto, e nem ela nem ele respondiam.
TEST(TerrainWalkTest, JuntoAPontaDeUmaArestaAlguemResponde)
{
    const std::vector<float> alturas = {
        0.019f,  -0.01f, -0.029f, 0.2f, 0.2f, 0.2f, 0.2f, //
        -0.004f, 0.046f, 0.079f,  0.8f, 0.8f, 0.8f, 0.8f, //
        -0.002f, 0.093f, 0.156f,  1.4f, 1.4f, 1.4f, 1.4f, //
        0.048f,  0.123f, 0.173f,  2.0f, 2.0f, 2.0f, 2.0f, //
        0.157f,  0.141f, 0.132f,  2.6f, 2.6f, 2.6f, 2.6f, //
        0.317f,  0.164f, 0.066f,  2.6f, 2.6f, 2.6f, 2.6f, //
        0.508f,  0.211f, 0.02f,   2.6f, 2.6f, 2.6f, 2.6f,
    };
    const Terrain penhasco = { alturas, 7, 7, 1.0f, { 3.0f, 0.0f, -16.0f } };
    const Solids  lugar{ std::vector<Aabb>{}, {}, penhasco };
    struct Caso
    {
        Vec3 pes;
        Vec3 vai;
    };
    for (const auto& [pes, vai]: { Caso{ { 5.653965f, 2.400000f, -12.022798f }, { -0.1744f, -3.0000f, 0.4348f } },
                                   Caso{ { 5.713092f, 1.845293f, -13.132961f }, { 1.3438f, -1.0000f, 0.3350f } },
                                   Caso{ { 5.661324f, 2.399885f, -12.073677f }, { 1.4945f, -2.0000f, 0.9009f } },
                                   Caso{ { 5.749789f, 1.874771f, -13.148635f }, { 0.2608f, -0.6667f, -0.6083f } } })
    {
        const Walk w = walk(standing(pes, kAltura, kRaio), vai, kDt, lugar, kDegrau);
        const auto dentro = contact(standing(pes + w.displacement, kAltura, kRaio), penhasco);
        EXPECT_LT(dentro ? dentro->depth : 0.0f, 2e-3f) << pes.x << ", " << pes.z;
    }
}

TEST(TerrainWalkTest, OElevadorSaiDoMorroELevaEAPortaEmpurraNele)
{
    // Uma encosta suave. O elevador nasce dentro dela, com o topo rente ao chao no meio.
    const Chao        chao(16.0f, 1.0f, [](const float x, float) { return x * 0.3f; });
    std::vector<Aabb> blocos = { { { -1.0f, -0.6f, -1.0f }, { 1.0f, 0.1f, 1.0f } } };
    const auto        lugar = [&] { return Solids{ blocos, {}, chao.terreno() }; };
    Corpo             c{ .pes = { -0.3f, 0.6f, 0.0f } };
    const auto        passo = [&](const Vec3& by) {
        Mover      anda[] = { { .box = 0, .by = by } };
        const Ride leva = carry(c.forma(), lugar(), anda);
        c.pes = c.pes + leva.displacement;
        blocos[0] = { blocos[0].min + by, blocos[0].max + by };
        EXPECT_LT(c.invasao(lugar()), 2e-3f); // antes de andar: o `walk` esconderia o erro
        c.andar({}, lugar());
        return leva;
    };
    for (int i = 0; i < 30; ++i)
    {
        passo({});
    }
    for (int i = 0; i < 120; ++i) // sobe 2,4 m
    {
        passo({ 0.0f, 0.02f, 0.0f });
        ASSERT_TRUE(c.noChao) << i;
        ASSERT_LT(c.invasao(lugar()), 2e-3f) << i;
    }
    EXPECT_NEAR(c.pes.y, 2.5f, 0.02f);
    bool levava = true;
    for (int i = 0; i < 130; ++i) // e desce ate o chao pegar o corpo de volta
    {
        const bool leva = passo({ 0.0f, -0.02f, 0.0f }).on.has_value();
        ASSERT_TRUE(c.noChao) << i;
        ASSERT_LT(c.invasao(lugar()), 2e-3f) << i;
        ASSERT_TRUE(levava || !leva) << i; // solto uma vez, nao volta
        levava = leva;
    }
    EXPECT_FALSE(levava);

    // Uma porta larga, morro acima e morro abaixo: o corpo vai com ela, sem entrar no chao.
    for (const float sentido: { 1.0f, -1.0f })
    {
        blocos[0] = { { sentido > 0.0f ? -3.3f : 3.0f, -3.0f, -2.0f }, { sentido > 0.0f ? -3.0f : 3.3f, 5.0f, 2.0f } };
        c = { .pes = { 0.0f, 0.3f, 0.0f } };
        for (int i = 0; i < 150; ++i)
        {
            const Ride r = passo({ 0.03f * sentido, 0.0f, 0.0f });
            ASSERT_FALSE(r.squeezedBy) << i;
            ASSERT_LT(c.invasao(lugar()), 5e-3f) << i;
        }
        EXPECT_GT(c.pes.x * sentido, 1.8f);
    }
}

TEST(TerrainWalkTest, OTerrenoSeguraEAperta)
{
    const Chao              plano(8.0f, 1.0f, [](float, float) { return 0.0f; });
    const Capsule           corpo = standing({}, kAltura, kRaio);
    const auto              desce = [&](const Aabb& bloco) {
        const std::vector<Aabb> blocos = { bloco };
        Mover                   anda[] = { { .box = 0, .by = { 0.0f, -0.1f, 0.0f } } };
        return carry(corpo, Solids{ blocos, {}, plano.terreno() }, anda);
    };
    // Apoiado nos dois, e so o bloco desce: quem segura e o terreno.
    const Ride fica = desce({ { -1.0f, -3.0f, -1.0f }, { 1.0f, 0.0f, 1.0f } });
    EXPECT_FALSE(fica.on);
    EXPECT_LT(length(fica.displacement), 1e-4f);
    // Uma laje que desce na cabeca aperta o corpo contra ele.
    EXPECT_EQ(desce({ { -2.0f, 1.85f, -2.0f }, { 2.0f, 2.2f, 2.0f } }).squeezedBy, 0u);
}

TEST(TerrainWalkTest, QuemComecaEmbaixoSaiParaCima)
{
    const Chao chao(10.0f, 1.0f, [](const float x, const float z) { return std::sin(x) + std::cos(z); });
    Corpo      c{ .pes = { 0.4f, -3.0f, 0.7f } };
    for (int i = 0; i < 60; ++i)
    {
        c.andar({}, chao.so());
    }
    EXPECT_TRUE(c.noChao);
    EXPECT_GT(c.pes.y, *heightAt(chao.terreno(), c.pes.x, c.pes.z) - 1e-3f);
}
