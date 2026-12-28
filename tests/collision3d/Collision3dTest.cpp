#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <optional>
#include <random>
#include <span>
#include <vector>

#include <cengine/collision3d/Contact.hpp>
#include <cengine/collision3d/Raycast.hpp>
#include <cengine/collision3d/Slide.hpp>
#include <cengine/collision3d/Sweep.hpp>

using namespace cengine::collision3d;
using namespace cengine::math3d;

namespace {

constexpr Aabb kCaixa = { { -1.0f, -1.0f, -1.0f }, { 1.0f, 1.0f, 1.0f } };

void esperaPerto(const Vec3& obtido, const Vec3& esperado, const float erro = 1e-4f)
{
    EXPECT_NEAR(obtido.x, esperado.x, erro);
    EXPECT_NEAR(obtido.y, esperado.y, erro);
    EXPECT_NEAR(obtido.z, esperado.z, erro);
}

/// Sorteio com semente fixa: o mesmo em toda maquina que rodar a suite.
struct Sorteio
{
    std::mt19937 motor{ 20261227 };

    float entre(const float a, const float b)
    {
        return a + (b - a) * (static_cast<float>(motor() % 100001u) / 100000.0f);
    }
    Vec3 ponto(const float r) { return { entre(-r, r), entre(-r, r), entre(-r, r) }; }
    Aabb caixa()
    {
        const Vec3 c = ponto(2.0f);
        const Vec3 h = { entre(0.05f, 1.5f), entre(0.05f, 1.5f), entre(0.05f, 1.5f) };
        return { c - h, c + h };
    }
};

float distancia(const Vec3& p, const Aabb& b)
{
    return length(p - Vec3{ std::clamp(p.x, b.min.x, b.max.x), std::clamp(p.y, b.min.y, b.max.y),
                            std::clamp(p.z, b.min.z, b.max.z) });
}

/// A esfera: uma capsula de comprimento zero.
Capsule bola(const Vec3& centro, const float raio) { return { centro, centro, raio }; }

Capsule movida(const Capsule& c, const Vec3& v) { return { c.a + v, c.b + v, c.radius }; }

} // namespace

// =============================================================================
// contact
// =============================================================================

TEST(Contact3dTest, EncostarContaEmTodasAsFormas)
{
    const Capsule esfera = bola({ 1.5f, 0.0f, 0.0f }, 0.5f);
    const Capsule capsula = { { 1.5f, -0.5f, 0.0f }, { 1.5f, 0.5f, 0.0f }, 0.5f };

    for (const auto& c: { contact(esfera, kCaixa), contact(capsula, kCaixa), contact(esfera, bola({}, 1.0f)),
                          contact(esfera, Capsule{ {}, {}, 1.0f }), contact(capsula, bola({}, 1.0f)),
                          contact(capsula, Capsule{ { 0.0f, -1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, 1.0f }) })
    {
        ASSERT_TRUE(c.has_value());
        EXPECT_NEAR(c->depth, 0.0f, 1e-5f);
        esperaPerto(c->normal, { 1.0f, 0.0f, 0.0f });
    }
    EXPECT_FALSE(contact(bola({ 1.51f, 0.0f, 0.0f }, 0.5f), kCaixa));
}

TEST(Contact3dTest, ANormalAfastaAPrimeiraEInverteComAOrdem)
{
    const Capsule esfera = bola({ 0.0f, 1.0f, 0.0f }, 1.0f);
    const Capsule capsula = { {}, {}, 0.5f };

    const auto ida = contact(esfera, capsula);
    const auto volta = contact(capsula, esfera);
    ASSERT_TRUE(ida && volta);
    esperaPerto(ida->normal, { 0.0f, 1.0f, 0.0f });
    esperaPerto(volta->normal, { 0.0f, -1.0f, 0.0f });
    EXPECT_NEAR(ida->depth, 0.5f, 1e-5f);
}

TEST(Contact3dTest, NaQuinaANormalEDiagonal)
{
    const auto c = contact(bola({ 1.3f, 0.0f, 1.3f }, 0.5f), kCaixa);
    ASSERT_TRUE(c);
    esperaPerto(c->normal, { std::sqrt(0.5f), 0.0f, std::sqrt(0.5f) });
    // O canto fica a 0.42: dentro do raio. A 0.36 em cada eixo ele escapa.
    EXPECT_FALSE(contact(bola({ 1.36f, 0.0f, 1.36f }, 0.5f), kCaixa));
}

TEST(Contact3dTest, MesmoCentroAindaDaUmaSaida)
{
    const Capsule emPe = standing({}, 2.0f, 0.5f);
    const auto    c = contact(emPe, emPe);
    ASSERT_TRUE(c);
    EXPECT_NEAR(length(c->normal), 1.0f, 1e-5f);
    EXPECT_NEAR(c->normal.y, 0.0f, 1e-5f); // de lado, e nao um em cima do outro
    EXPECT_NEAR(c->depth, 1.0f, 1e-5f);

    const auto esferas = contact(bola({}, 1.0f), bola({}, 1.0f));
    ASSERT_TRUE(esferas);
    EXPECT_NEAR(length(esferas->normal), 1.0f, 1e-5f);
}

TEST(Contact3dTest, CapsulaDeitadaTocaPeloMeio)
{
    // As duas pontas estao longe da caixa; so o meio passa por cima dela.
    const auto c = contact(Capsule{ { -5.0f, 1.2f, 0.0f }, { 5.0f, 1.2f, 0.0f }, 0.5f }, kCaixa);
    ASSERT_TRUE(c);
    esperaPerto(c->normal, { 0.0f, 1.0f, 0.0f });
    EXPECT_NEAR(c->depth, 0.3f, 1e-5f);
}

TEST(Contact3dTest, StandingRespeitaAAlturaEMinguaParaEsfera)
{
    const Capsule c = standing({ 1.0f, 2.0f, 3.0f }, 1.8f, 0.4f);
    esperaPerto(c.a, { 1.0f, 2.4f, 3.0f });
    esperaPerto(c.b, { 1.0f, 3.4f, 3.0f });

    const Capsule baixa = standing({}, 0.1f, 0.4f);
    esperaPerto(baixa.a, baixa.b);
}

TEST(Contact3dTest, CapsulaContraCaixaBateComAForcaBruta)
{
    Sorteio s;
    int     tocaram = 0;
    int     atravessadas = 0;
    for (int i = 0; i < 3000; ++i)
    {
        const Aabb    caixa = s.caixa();
        const Capsule c = { s.ponto(3.0f), s.ponto(3.0f), s.entre(0.05f, 0.8f) };

        float menor = 1e9f;
        for (int k = 0; k <= 400; ++k)
        {
            menor = std::min(menor, distancia(c.a + (c.b - c.a) * (static_cast<float>(k) / 400.0f), caixa));
        }

        const auto obtido = contact(c, caixa);
        const float folga = 0.02f; // o passo da amostragem
        if (menor > c.radius + folga)
        {
            EXPECT_FALSE(obtido) << i;
        }
        if (menor < c.radius)
        {
            ASSERT_TRUE(obtido) << i;
            ++tocaram;
            EXPECT_NEAR(length(obtido->normal), 1.0f, 1e-4f) << i;
            if (menor > folga)
            {
                EXPECT_NEAR(obtido->depth, c.radius - menor, folga) << i;
            }
            else
            {
                ++atravessadas;
            }
            // Empurrar pela resposta separa, e so ate encostar.
            const auto depois = contact(movida(c, obtido->normal * (obtido->depth + 1e-3f)), caixa);
            EXPECT_FALSE(depois) << i;
        }
    }
    EXPECT_GT(tocaram, 500);
    EXPECT_GT(atravessadas, 100);
}

TEST(Contact3dTest, CapsulaContraCapsulaBateComAForcaBruta)
{
    Sorteio s;
    for (int i = 0; i < 400; ++i)
    {
        const Capsule a = { s.ponto(2.0f), s.ponto(2.0f), s.entre(0.1f, 0.8f) };
        const Capsule b = { s.ponto(2.0f), s.ponto(2.0f), s.entre(0.1f, 0.8f) };
        float         menor = 1e9f;
        for (int k = 0; k <= 100; ++k)
        {
            for (int j = 0; j <= 100; ++j)
            {
                menor = std::min(menor, length(a.a + (a.b - a.a) * (static_cast<float>(k) / 100.0f) -
                                               (b.a + (b.b - b.a) * (static_cast<float>(j) / 100.0f))));
            }
        }
        const float alcance = a.radius + b.radius;
        const auto  obtido = contact(a, b);
        if (menor < alcance)
        {
            ASSERT_TRUE(obtido) << i;
            EXPECT_NEAR(obtido->depth, alcance - menor, 0.08f) << i;
        }
        else if (menor > alcance + 0.08f)
        {
            EXPECT_FALSE(obtido) << i;
        }
    }
}

// =============================================================================
// raycast
// =============================================================================

TEST(Raycast3dTest, AcertaAFaceDaFrente)
{
    const Ray raio = { { 5.0f, 0.0f, 0.0f }, { -3.0f, 0.0f, 0.0f } }; // direcao nao unitaria

    for (const auto& hit: { raycast(raio, kCaixa), raycast(raio, bola({}, 1.0f)),
                            raycast(raio, Capsule{ { 0.0f, -1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, 1.0f }) })
    {
        ASSERT_TRUE(hit);
        EXPECT_NEAR(hit->distance, 4.0f, 1e-4f); // em unidades de mundo
        esperaPerto(hit->point, { 1.0f, 0.0f, 0.0f });
        esperaPerto(hit->normal, { 1.0f, 0.0f, 0.0f });
    }
}

TEST(Raycast3dTest, OQueEstaAtrasOuLongeDemaisNaoConta)
{
    const Capsule capsula = { { 0.0f, -1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, 1.0f };
    const Ray     deCostas = { { 5.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f } };
    const Ray     curto = { { 5.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, 3.9f };
    const Ray     semDirecao = { { 5.0f, 0.0f, 0.0f }, {} };
    for (const Ray& r: { deCostas, curto, semDirecao })
    {
        EXPECT_FALSE(raycast(r, kCaixa));
        EXPECT_FALSE(raycast(r, bola({}, 1.0f)));
        EXPECT_FALSE(raycast(r, capsula));
    }
}

TEST(Raycast3dTest, NascerDentroAcertaNaHora)
{
    const Ray raio = { { 0.1f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };
    for (const auto& hit: { raycast(raio, kCaixa), raycast(raio, bola({}, 1.0f)) })
    {
        ASSERT_TRUE(hit);
        EXPECT_FLOAT_EQ(hit->distance, 0.0f);
        esperaPerto(hit->normal, { 0.0f, 0.0f, -1.0f });
    }
}

TEST(Raycast3dTest, BateComAForcaBruta)
{
    Sorteio s;
    int     acertos = 0;
    for (int i = 0; i < 1500; ++i)
    {
        const Aabb    caixa = s.caixa();
        const Capsule capsula = { s.ponto(2.0f), s.ponto(2.0f), s.entre(0.2f, 1.0f) };
        const Vec3    origem = s.ponto(6.0f);
        const Vec3    dir = normalized(s.ponto(2.0f) - origem);
        const Ray     raio = { origem, dir, 20.0f };

        // Anda pelo raio e guarda o primeiro ponto que cai dentro de cada forma.
        float naCaixa = -1.0f;
        float naCapsula = -1.0f;
        for (float t = 0.0f; t < 20.0f; t += 0.01f)
        {
            const Vec3 p = origem + dir * t;
            if (naCaixa < 0.0f && distancia(p, caixa) == 0.0f)
            {
                naCaixa = t;
            }
            const Vec3  eixo = capsula.b - capsula.a;
            const float k = std::clamp(dot(p - capsula.a, eixo) / dot(eixo, eixo), 0.0f, 1.0f);
            if (naCapsula < 0.0f && length(p - (capsula.a + eixo * k)) <= capsula.radius)
            {
                naCapsula = t;
            }
        }

        // A amostragem pode pular um raspao; o contrario nao pode acontecer.
        if (naCaixa >= 0.0f)
        {
            const auto hit = raycast(raio, caixa);
            ASSERT_TRUE(hit) << i;
            EXPECT_NEAR(hit->distance, naCaixa, 0.012f) << i;
            ++acertos;
        }
        if (naCapsula >= 0.0f)
        {
            const auto hit = raycast(raio, capsula);
            ASSERT_TRUE(hit) << i;
            EXPECT_NEAR(hit->distance, naCapsula, 0.012f) << i;
            EXPECT_LE(dot(hit->normal, dir), 1e-3f) << i;
            ++acertos;
        }
    }
    EXPECT_GT(acertos, 400); // a comparacao nao ficou vazia
}

// =============================================================================
// slide
// =============================================================================

namespace {

const Capsule kCorpo = standing({}, 1.8f, 0.4f);

/// Uma parede no plano x = 2, larga e alta.
constexpr Aabb kParede = { { 2.0f, 0.0f, -50.0f }, { 2.5f, 3.0f, 50.0f } };

} // namespace

TEST(Slide3dTest, SemNadaNoCaminhoAndaTudo)
{
    esperaPerto(slide(kCorpo, { 3.0f, 0.0f, -4.0f }, {}), { 3.0f, 0.0f, -4.0f });
}

TEST(Slide3dTest, DeFrenteParaNaParede)
{
    const Aabb caixas[] = { kParede };
    esperaPerto(slide(kCorpo, { 10.0f, 0.0f, 0.0f }, caixas), { 1.6f, 0.0f, 0.0f }, 1e-3f);
}

TEST(Slide3dTest, NaDiagonalDeslizaEGuardaOMovimentoAoLongoDaParede)
{
    const Aabb caixas[] = { kParede };
    esperaPerto(slide(kCorpo, { 10.0f, 0.0f, 10.0f }, caixas), { 1.6f, 0.0f, 10.0f }, 1e-2f);
}

TEST(Slide3dTest, NoCantoPara)
{
    const Aabb caixas[] = { kParede, { { -50.0f, 0.0f, 2.0f }, { 50.0f, 3.0f, 2.5f } } };
    esperaPerto(slide(kCorpo, { 10.0f, 0.0f, 10.0f }, caixas), { 1.6f, 0.0f, 1.6f }, 1e-2f);
}

TEST(Slide3dTest, RapidoContraParedeFinaNaoAtravessa)
{
    const Aabb caixas[] = { { { 2.0f, 0.0f, -50.0f }, { 2.001f, 3.0f, 50.0f } } };
    EXPECT_LE(slide(kCorpo, { 1000.0f, 0.0f, 0.0f }, caixas).x, 1.601f);
}

TEST(Slide3dTest, NaFrestaEstreitaDemaisNaoEntra)
{
    // 0.6 de abertura para um corpo de 0.8.
    const Aabb caixas[] = { { { 2.0f, 0.0f, -50.0f }, { 4.0f, 3.0f, -0.3f } },
                            { { 2.0f, 0.0f, 0.3f }, { 4.0f, 3.0f, 50.0f } } };
    EXPECT_LT(slide(kCorpo, { 10.0f, 0.0f, 0.0f }, caixas).x, 2.0f);
}

TEST(Slide3dTest, PorUmaPortaPassa)
{
    const Aabb caixas[] = { { { 2.0f, 0.0f, -50.0f }, { 4.0f, 3.0f, -0.5f } },
                            { { 2.0f, 0.0f, 0.5f }, { 4.0f, 3.0f, 50.0f } } };
    esperaPerto(slide(kCorpo, { 10.0f, 0.0f, 0.0f }, caixas), { 10.0f, 0.0f, 0.0f }, 1e-3f);
}

TEST(Slide3dTest, ComecandoDentroSaiMesmoParado)
{
    const Aabb caixas[] = { { { 0.2f, 0.0f, -5.0f }, { 5.0f, 3.0f, 5.0f } } };
    esperaPerto(slide(kCorpo, {}, caixas), { -0.2f, 0.0f, 0.0f }, 1e-3f);
}

TEST(Slide3dTest, EntradaInvalidaNaoAnda)
{
    const float inf = std::numeric_limits<float>::infinity();
    esperaPerto(slide({ {}, {}, 0.0f }, { 1.0f, 0.0f, 0.0f }, {}), {});
    esperaPerto(slide(kCorpo, { inf, 0.0f, 0.0f }, {}), {});
    esperaPerto(slide(kCorpo, { std::nanf(""), 0.0f, 0.0f }, {}), {});
}

TEST(Slide3dTest, DeslocamentoAbsurdoTermina)
{
    const Vec3 andou = slide(kCorpo, { 1e12f, 0.0f, 0.0f }, {});
    EXPECT_GT(andou.x, 0.0f);
    EXPECT_LE(andou.x, 1e12f);
}

TEST(Slide3dTest, PasseioLongoNumaArenaCheiaNuncaTerminaDentroDeNadaNemForaDela)
{
    std::vector<Aabb> caixas = { { { -10.1f, 0.0f, -10.1f }, { -10.0f, 3.0f, 10.1f } },
                                 { { 10.0f, 0.0f, -10.1f }, { 10.1f, 3.0f, 10.1f } },
                                 { { -10.1f, 0.0f, -10.1f }, { 10.1f, 3.0f, -10.0f } },
                                 { { -10.1f, 0.0f, 10.0f }, { 10.1f, 3.0f, 10.1f } } };
    Sorteio           s;
    while (caixas.size() < 24)
    {
        const Vec3 c = { s.entre(-9.0f, 9.0f), 0.0f, s.entre(-9.0f, 9.0f) };
        if (length(c) > 2.5f)
        {
            caixas.push_back({ { c.x - s.entre(0.05f, 1.0f), 0.0f, c.z - s.entre(0.05f, 1.0f) },
                               { c.x + s.entre(0.05f, 1.0f), 3.0f, c.z + s.entre(0.05f, 1.0f) } });
        }
    }

    Vec3 pos = {};
    for (int i = 0; i < 5000; ++i)
    {
        const Vec3 querer = { s.entre(-3.0f, 3.0f), 0.0f, s.entre(-3.0f, 3.0f) };
        pos = pos + slide(movida(kCorpo, pos), querer, caixas);

        ASSERT_LT(std::fabs(pos.x), 9.61f) << i;
        ASSERT_LT(std::fabs(pos.z), 9.61f) << i;
        ASSERT_NEAR(pos.y, 0.0f, 1e-3f) << i; // ninguem sobe em parede
        for (const Aabb& caixa: caixas)
        {
            const auto c = contact(movida(kCorpo, pos), caixa);
            ASSERT_TRUE(!c || c->depth < 1e-3f) << i << " profundidade " << c->depth;
        }
    }
}

// =============================================================================
// sweep
// =============================================================================

TEST(Sweep3dTest, AEsferaParaEncostadaENaoComOCentroNaFace)
{
    const Ray passo = { { 5.0f, 0.5f, 0.0f }, { -10.0f, 0.0f, 0.0f }, 50.0f };
    for (const auto& hit: { sweep(passo, 0.5f, kCaixa),
                            sweep(passo, 0.5f, Capsule{ { 0.0f, -1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, 1.0f }) })
    {
        ASSERT_TRUE(hit);
        EXPECT_NEAR(hit->distance, 3.5f, 1e-4f);
        esperaPerto(hit->point, { 1.0f, 0.5f, 0.0f });
        esperaPerto(hit->normal, { 1.0f, 0.0f, 0.0f });
    }
}

TEST(Sweep3dTest, PassaRenteAQuinaSemParar)
{
    // O centro passa a 0,57 da quina: a caixa engordada por igual acertaria.
    const Ray diagonal = { { 1.4f, 0.0f, 5.0f }, { 0.0f, 0.0f, -1.0f }, 3.6f };
    const Ray fora = { { 1.8f, 0.0f, 1.0f }, { -1.0f, 0.0f, 1.0f }, 1.0f };
    EXPECT_FALSE(sweep(fora, 0.5f, kCaixa));
    EXPECT_TRUE(raycast(fora, Aabb{ { -1.5f, -1.5f, -1.5f }, { 1.5f, 1.5f, 1.5f } }));

    const auto naQuina = sweep(diagonal, 0.5f, kCaixa);
    ASSERT_FALSE(naQuina); // para em z = 1.4, e so tocaria em 1.3
    const auto chegando = sweep({ diagonal.origin, diagonal.direction, 3.71f }, 0.5f, kCaixa);
    ASSERT_TRUE(chegando);
    EXPECT_NEAR(chegando->distance, 3.7f, 1e-3f);
    esperaPerto(chegando->normal, { 0.8f, 0.0f, 0.6f }, 1e-3f);
}

TEST(Sweep3dTest, UmPassoEnormeNaoAtravessaUmaChapaFina)
{
    const Aabb chapa = { { 4.0f, 0.0f, -2.0f }, { 4.01f, 2.0f, 2.0f } };
    const auto hit = sweep({ { -500.0f, 1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, 1000.0f }, 0.1f, chapa);
    ASSERT_TRUE(hit);
    EXPECT_NEAR(hit->distance, 503.9f, 1e-3f);
}

TEST(Sweep3dTest, SemEspessuraEORaio)
{
    const Ray  raio = { { 5.0f, 0.2f, 0.3f }, { -1.0f, 0.0f, 0.0f } };
    const auto fino = sweep(raio, 0.0f, kCaixa);
    const auto igual = raycast(raio, kCaixa);
    ASSERT_TRUE(fino && igual);
    EXPECT_FLOAT_EQ(fino->distance, igual->distance);
    esperaPerto(fino->point, igual->point);
}

TEST(Sweep3dTest, ComecarEncostadoAcertaNaHora)
{
    for (const auto& hit: { sweep({ { 1.2f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, 1.0f }, 0.5f, kCaixa),
                            sweep({ { 0.7f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, 1.0f }, 0.5f, bola({}, 0.5f)) })
    {
        ASSERT_TRUE(hit);
        EXPECT_FLOAT_EQ(hit->distance, 0.0f);
        esperaPerto(hit->normal, { -1.0f, 0.0f, 0.0f });
    }
}

TEST(Sweep3dTest, BateComAForcaBruta)
{
    Sorteio s;
    int     acertos = 0;
    int     erros = 0;
    for (int i = 0; i < 1500; ++i)
    {
        const Aabb    caixa = s.caixa();
        const Capsule capsula = { s.ponto(2.0f), s.ponto(2.0f), s.entre(0.1f, 0.8f) };
        const float   raio = s.entre(0.05f, 0.8f);
        const Vec3    origem = s.ponto(6.0f);
        const Vec3    dir = normalized(s.ponto(3.0f) - origem);

        float naCaixa = -1.0f;
        float naCapsula = -1.0f;
        float maisPertoDaCaixa = 100.0f;
        for (float t = 0.0f; t < 15.0f; t += 0.01f)
        {
            const Vec3 p = origem + dir * t;
            maisPertoDaCaixa = std::min(maisPertoDaCaixa, distancia(p, caixa));
            if (naCaixa < 0.0f && distancia(p, caixa) <= raio)
            {
                naCaixa = t;
            }
            const Vec3  eixo = capsula.b - capsula.a;
            const float k = std::clamp(dot(p - capsula.a, eixo) / dot(eixo, eixo), 0.0f, 1.0f);
            if (naCapsula < 0.0f && length(p - (capsula.a + eixo * k)) <= capsula.radius + raio)
            {
                naCapsula = t;
            }
        }

        const auto hit = sweep({ origem, dir, 15.0f }, raio, caixa);
        if (naCaixa >= 0.0f)
        {
            ASSERT_TRUE(hit) << i;
            // Um raspao entra tao de lado que a amostragem demora a perceber.
            EXPECT_LE(hit->distance, naCaixa + 1e-3f) << i;
            const Vec3 parou = origem + dir * hit->distance;
            if (hit->distance > 0.0f)
            {
                EXPECT_NEAR(distancia(parou, caixa), raio, 2e-3f) << i; // encostada, nem dentro nem longe
                EXPECT_NEAR(length(parou - hit->point), raio, 2e-3f) << i;
                EXPECT_LE(dot(hit->normal, dir), 1e-2f) << i;
            }
            ++acertos;
        }
        else if (maisPertoDaCaixa > raio + 0.01f)
        {
            EXPECT_FALSE(hit) << i; // e quem nao encosta nao e parado
            ++erros;
        }
        if (naCapsula >= 0.0f)
        {
            const auto naOutra = sweep({ origem, dir, 15.0f }, raio, capsula);
            ASSERT_TRUE(naOutra) << i;
            EXPECT_LE(naOutra->distance, naCapsula + 1e-3f) << i;
            ++acertos;
        }
    }
    EXPECT_GT(acertos, 400);
    EXPECT_GT(erros, 100);
}

// =============================================================================
// raycast e sweep contra uma lista
// =============================================================================

TEST(ListaDeCaixas3dTest, VaziaNaoAcertaNada)
{
    const Ray raio = { { 5.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f } };
    EXPECT_FALSE(raycast(raio, std::span<const Aabb>{}));
    EXPECT_FALSE(sweep(raio, 0.5f, std::span<const Aabb>{}));
}

TEST(ListaDeCaixas3dTest, AMaisProximaValeEmQualquerPosicaoDaLista)
{
    const Aabb perto = { { 2.0f, -1.0f, -1.0f }, { 3.0f, 1.0f, 1.0f } };
    const Aabb foraDoCaminho = { { 4.0f, 5.0f, -1.0f }, { 4.5f, 6.0f, 1.0f } };
    const Ray  raio = { { 6.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f } };

    for (const std::vector<Aabb>& caixas: { std::vector{ perto, kCaixa, foraDoCaminho }, std::vector{ foraDoCaminho, kCaixa, perto } })
    {
        const auto fino = raycast(raio, caixas);
        const auto grosso = sweep(raio, 0.5f, caixas);
        ASSERT_TRUE(fino && grosso);
        EXPECT_NEAR(fino->distance, 3.0f, 1e-4f);
        EXPECT_NEAR(grosso->distance, 2.5f, 1e-4f);
    }
}

TEST(ListaDeCaixas3dTest, NoEmpateValeAPrimeira)
{
    // O raio entra pela diagonal exatamente na aresta x = 1, z = 1. Uma caixa esta
    // de um lado dela e a outra do outro: mesma distancia, normais diferentes.
    const Aabb emX = { { 0.0f, -1.0f, -1.0f }, { 1.0f, 1.0f, 2.0f } };
    const Aabb emZ = { { -1.0f, -1.0f, 0.0f }, { 2.0f, 1.0f, 1.0f } };
    const Ray  raio = { { 3.0f, 0.0f, 3.0f }, { -1.0f, 0.0f, -1.0f } };

    const auto soX = raycast(raio, emX);
    const auto soZ = raycast(raio, emZ);
    ASSERT_TRUE(soX && soZ);
    ASSERT_EQ(soX->distance, soZ->distance);
    ASSERT_NE(soX->normal.x, soZ->normal.x);

    EXPECT_EQ(raycast(raio, std::vector{ emX, emZ })->normal.x, soX->normal.x);
    EXPECT_EQ(raycast(raio, std::vector{ emZ, emX })->normal.x, soZ->normal.x);
    EXPECT_EQ(sweep(raio, 0.0f, std::vector{ emX, emZ })->normal.x, soX->normal.x);
    EXPECT_EQ(sweep(raio, 0.0f, std::vector{ emZ, emX })->normal.x, soZ->normal.x);
}

TEST(ListaDeCaixas3dTest, BateComOLacoEscritoAMao)
{
    Sorteio s;
    int     acertos = 0;
    int     erros = 0;
    for (int i = 0; i < 3000; ++i)
    {
        std::vector<Aabb> caixas;
        while (caixas.size() < 8)
        {
            caixas.push_back(s.caixa());
        }
        const float raio = s.entre(0.05f, 0.8f);
        const Vec3  origem = s.ponto(8.0f);
        const Ray   caminho = { origem, s.ponto(2.0f) - origem, s.entre(1.0f, 15.0f) };

        std::optional<RayHit> fino;
        std::optional<RayHit> grosso;
        for (const Aabb& caixa: caixas)
        {
            if (const auto h = raycast(caminho, caixa); h && (!fino || h->distance < fino->distance))
            {
                fino = h;
            }
            if (const auto h = sweep(caminho, raio, caixa); h && (!grosso || h->distance < grosso->distance))
            {
                grosso = h;
            }
        }

        const auto finoDaLista = raycast(caminho, caixas);
        const auto grossoDaLista = sweep(caminho, raio, caixas);
        ASSERT_EQ(finoDaLista.has_value(), fino.has_value()) << i;
        ASSERT_EQ(grossoDaLista.has_value(), grosso.has_value()) << i;
        if (fino)
        {
            EXPECT_EQ(finoDaLista->distance, fino->distance) << i;
            esperaPerto(finoDaLista->normal, fino->normal);
        }
        if (grosso)
        {
            EXPECT_EQ(grossoDaLista->distance, grosso->distance) << i;
            esperaPerto(grossoDaLista->point, grosso->point);
            ++acertos;
        }
        else
        {
            ++erros;
        }
    }
    EXPECT_GT(acertos, 500);
    EXPECT_GT(erros, 100);
}
