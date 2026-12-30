#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <random>
#include <vector>

#include <cengine/collision3d/Contact.hpp>
#include <cengine/collision3d/Slide.hpp>
#include <cengine/collision3d/Sweep.hpp>
#include <cengine/collision3d/Terrain.hpp>

// O terreno olha so as casas por onde passa. A regua e uma conta lenta, com o dobro da precisao, que
// olha todos os triangulos e nao sabe de grade nenhuma: as duas tem de dar o mesmo em morros
// sorteados.

namespace {

using namespace cengine::collision3d;
using cengine::math3d::dot;
using cengine::math3d::length;
using cengine::math3d::normalized;
using cengine::math3d::Vec3;

struct P
{
    double x, y, z;
};
P      operator+(const P& a, const P& b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
P      operator-(const P& a, const P& b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
P      operator*(const P& a, const double k) { return { a.x * k, a.y * k, a.z * k }; }
double ponto(const P& a, const P& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
P      cruz(const P& a, const P& b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
double tamanho(const P& a) { return std::sqrt(ponto(a, a)); }
P      de(const Vec3& v) { return { v.x, v.y, v.z }; }

using Tri = std::array<P, 3>;

double ateSegmento(const P& p, const P& a, const P& b)
{
    const P d = b - a;
    return tamanho(p - (a + d * std::clamp(ponto(p - a, d) / ponto(d, d), 0.0, 1.0)));
}

double ateTriangulo(const P& p, const Tri& t)
{
    const P n = cruz(t[1] - t[0], t[2] - t[0]);
    bool    dentro = true;
    double  perto = 1e30;
    for (int i = 0; i < 3; ++i)
    {
        const P& a = t[i];
        const P& b = t[(i + 1) % 3];
        dentro = dentro && ponto(cruz(b - a, p - a), n) >= 0.0;
        perto = std::min(perto, ateSegmento(p, a, b));
    }
    return dentro ? std::fabs(ponto(p - t[0], n)) / tamanho(n) : perto;
}

struct Morro
{
    std::mt19937       gerador;
    std::vector<float> alturas;
    Terrain            terreno;
    std::vector<Tri>   tris;

    explicit Morro(const unsigned semente, const float alto = 1.5f, const int colunas = 8, const int linhas = 7)
        : gerador(semente)
    {
        for (int i = 0; i < colunas * linhas; ++i)
        {
            alturas.push_back(entre(-alto, alto));
        }
        terreno = { alturas, colunas, linhas, 0.7f, { -2.0f, 0.5f, -2.2f } };
        const auto em = [&](const int i, const int j) {
            return P{ -2.0f + 0.7f * i, 0.5f + alturas[static_cast<std::size_t>(j * colunas + i)], -2.2f + 0.7f * j };
        };
        for (int j = 0; j + 1 < linhas; ++j)
        {
            for (int i = 0; i + 1 < colunas; ++i)
            {
                tris.push_back({ em(i, j), em(i + 1, j + 1), em(i + 1, j) });
                tris.push_back({ em(i, j), em(i, j + 1), em(i + 1, j + 1) });
            }
        }
    }

    float entre(const float a, const float b) { return std::uniform_real_distribution<float>(a, b)(gerador); }
    Vec3  perto() { return { entre(-3.0f, 4.0f), entre(-1.5f, 4.0f), entre(-3.0f, 3.0f) }; }
    Vec3  acima() { return { entre(-3.0f, 4.0f), entre(2.6f, 5.0f), entre(-3.0f, 3.0f) }; }

    [[nodiscard]] double distancia(const P& p) const
    {
        double menor = 1e30;
        for (const Tri& t: tris)
        {
            menor = std::min(menor, ateTriangulo(p, t));
        }
        return menor;
    }
};

/// O primeiro triangulo que o raio cruza, olhando todos.
std::optional<double> raioLento(const Morro& m, const P& o, const P& d, const double longe)
{
    std::optional<double> menor;
    for (const Tri& t: m.tris)
    {
        const P      n = cruz(t[1] - t[0], t[2] - t[0]);
        const double v = ponto(d, n);
        if (v >= 0.0)
        {
            continue;
        }
        const double k = ponto(t[0] - o, n) / v;
        const P      p = o + d * k;
        bool         dentro = k >= 0.0 && k <= longe;
        for (int i = 0; i < 3; ++i)
        {
            dentro = dentro && ponto(cruz(t[(i + 1) % 3] - t[i], p - t[i]), n) >= -1e-9;
        }
        if (dentro && (!menor || k < *menor))
        {
            menor = k;
        }
    }
    return menor;
}

/// Anda sempre o tanto que ainda falta para encostar: nunca passa por cima de nada.
std::optional<double> esferaLenta(const Morro& m, const P& o, const P& d, const double raio, const double longe)
{
    double k = 0.0;
    for (int i = 0; i < 4000 && k <= longe; ++i)
    {
        const double falta = m.distancia(o + d * k) - raio;
        if (falta < 1e-6)
        {
            return k;
        }
        k += falta;
    }
    return std::nullopt;
}

TEST(TerrainTest, ORaioDaOMesmoQueOlharTodosOsTriangulos)
{
    int acertos = 0;
    for (unsigned s = 0; s < 40; ++s)
    {
        Morro m(s);
        for (int i = 0; i < 500; ++i)
        {
            const Vec3 o = m.acima();
            // Um em cada quatro anda reto, em cima das linhas da grade ou a prumo.
            Vec3 d = normalized(m.perto() - o);
            Vec3 de0 = o;
            if (i % 4 == 0)
            {
                de0 = { -2.0f + 0.7f * static_cast<float>(i % 8), 3.0f, -2.2f + 0.7f * static_cast<float>(i % 7) };
                d = i % 3 == 0 ? Vec3{ 0.0f, -1.0f, 0.0f } : normalized(i % 3 == 1 ? Vec3{ 1.0f, -0.5f, 0.0f } : Vec3{ 1.0f, -0.6f, 1.0f });
            }
            const auto hit = raycast(Ray{ de0, d, 6.0f }, m.terreno);
            const auto certo = raioLento(m, de(de0), de(d), 6.0);
            if (hit.has_value() != certo.has_value())
            {
                // So pode ser na beirada do terreno, ou no fim do raio.
                const double k = hit ? hit->distance : *certo;
                const P      p = de(de0) + de(d) * k;
                const double borda = std::min({ std::fabs(p.x + 2.0), std::fabs(p.x - 2.9), std::fabs(p.z + 2.2), std::fabs(p.z - 2.0), std::fabs(k - 6.0) });
                EXPECT_LT(borda, 1e-4) << "morro " << s << " raio " << i;
                continue;
            }
            if (hit)
            {
                ++acertos;
                EXPECT_NEAR(hit->distance, *certo, 2e-4) << "morro " << s << " raio " << i;
                EXPECT_LT(m.distancia(de(hit->point)), 1e-4);
                EXPECT_LE(dot(hit->normal, d), 0.0f);
                EXPECT_NEAR(length(hit->normal), 1.0f, 1e-5f);
            }
        }
    }
    EXPECT_GT(acertos, 5000);
}

TEST(TerrainTest, AEsferaDaOMesmoQueOlharTodosOsTriangulos)
{
    int acertos = 0;
    for (unsigned s = 0; s < 20; ++s)
    {
        Morro m(s, s % 2 ? 0.4f : 1.5f);
        for (int i = 0; i < 100; ++i)
        {
            const float raio = m.entre(0.05f, 1.0f);
            const Vec3  o = m.acima() + Vec3{ 0.0f, 0.5f, 0.0f };
            const Vec3  d = normalized(m.perto() - o);
            const auto  hit = sweep(Ray{ o, d, 7.0f }, raio, m.terreno);
            const auto  certo = esferaLenta(m, de(o), de(d), raio, 7.0);
            if (hit.has_value() != certo.has_value())
            {
                // De raspao, ou no fim do caminho.
                const double k = hit ? hit->distance : *certo;
                const bool   raspou = std::fabs(m.distancia(de(o) + de(d) * k) - raio) < 1e-3 || k > 6.999;
                EXPECT_TRUE(raspou && (!hit || std::fabs(dot(hit->normal, d)) < 0.05f || k > 6.999)) << s << " " << i;
                continue;
            }
            if (hit)
            {
                ++acertos;
                // De raspao, um fio de distancia anda bastante ao longo do caminho.
                EXPECT_NEAR(hit->distance, *certo, 1e-4 + 1e-4 / std::max(0.02, std::fabs((double)dot(hit->normal, d)))) << s << " " << i;
                const Vec3 centro = o + d * hit->distance;
                EXPECT_NEAR(length(centro - hit->point), raio, 1e-3f);
                EXPECT_NEAR(m.distancia(de(centro)), raio, 1e-3);
                EXPECT_GT(dot(hit->normal, centro - hit->point), raio * 0.99f);
            }
        }
    }
    EXPECT_GT(acertos, 1000);
}

TEST(TerrainTest, OContatoMedeADistanciaCertaESolta)
{
    int leves = 0;
    int fundos = 0;
    for (unsigned s = 0; s < 40; ++s)
    {
        Morro m(s, s % 2 ? 0.4f : 1.5f);
        for (int i = 0; i < 250; ++i)
        {
            const Vec3    a = m.perto();
            const Vec3    b = i % 2 ? a + Vec3{ 0.0f, m.entre(0.0f, 1.5f), 0.0f } : m.perto();
            const Capsule c = { a, b, m.entre(0.1f, 0.8f) };

            // A distancia ate cada triangulo so tem um vale ao longo do eixo.
            const auto em = [&](const double k, const Tri& t) { return ateTriangulo(de(a) + (de(b) - de(a)) * k, t); };
            double     perto = 1e30;
            for (const Tri& t: m.tris)
            {
                double x = 0.0;
                double y = 1.0;
                for (int k = 0; k < 40; ++k)
                {
                    const double u = x + (y - x) / 3.0;
                    const double v = y - (y - x) / 3.0;
                    const bool   antes = em(u, t) < em(v, t);
                    (antes ? y : x) = antes ? v : u;
                }
                perto = std::min(perto, em(x, t));
            }
            bool embaixo = false;
            bool naLinha = false; // rente ao chao, tanto faz de que lado a conta cai
            for (int k = 0; k <= 400; ++k)
            {
                const Vec3 p = a + (b - a) * (static_cast<float>(k) / 400.0f);
                const auto h = heightAt(m.terreno, p.x, p.z);
                embaixo = embaixo || (h && p.y < *h);
                naLinha = naLinha || (h && std::fabs(p.y - *h) < 0.02f);
            }
            const auto toque = contact(c, m.terreno);
            if (!embaixo && !naLinha)
            {
                ASSERT_EQ(toque.has_value(), perto <= c.radius) << s << " " << i << " " << perto - c.radius;
                if (toque)
                {
                    ++leves;
                    EXPECT_NEAR(toque->depth, c.radius - perto, 1e-4) << s << " " << i;
                    EXPECT_NEAR(length(toque->normal), 1.0f, 1e-4f);
                }
            }
            else if (embaixo && !naLinha)
            {
                ++fundos;
                ASSERT_TRUE(toque) << s << " " << i;
                const Vec3 sobe = toque->normal * (toque->depth + 1e-3f);
                const auto depois = contact(Capsule{ a + sobe, b + sobe, c.radius }, m.terreno);
                EXPECT_FALSE(depois) << s << " " << i << " " << (depois ? depois->depth : 0.0f);
                EXPECT_LT(toque->depth, 8.0f);
            }
        }
    }
    EXPECT_GT(leves, 500);
    EXPECT_GT(fundos, 500);
}

TEST(TerrainTest, NaEmendaNaoHaPorOndeEscapar)
{
    // Exatamente em cima dos pontos, das linhas e dos cortes, e a um fio deles.
    for (unsigned s = 0; s < 10; ++s)
    {
        Morro m(s);
        for (int i = 0; i <= 28; ++i)
        {
            for (int j = 0; j <= 24; ++j)
            {
                for (const float fio: { 0.0f, 1e-7f, -1e-7f })
                {
                    const float x = std::clamp(-2.0f + 0.175f * static_cast<float>(i) + fio, -1.9999f, 2.8999f);
                    const float z = std::clamp(-2.2f + 0.175f * static_cast<float>(j) - fio, -2.1999f, 1.9999f);
                    const float h = *heightAt(m.terreno, x, z);
                    for (const Vec3& d: { Vec3{ 0.0f, -1.0f, 0.0f }, Vec3{ 1e-6f, -1.0f, 0.0f }, Vec3{ -1e-6f, -1.0f, 1e-6f } })
                    {
                        const auto hit = raycast(Ray{ { x, 9.0f, z }, d }, m.terreno);
                        ASSERT_TRUE(hit) << s << " " << i << " " << j;
                        EXPECT_NEAR(hit->point.y, h, 2e-4f);
                        ASSERT_TRUE(sweep(Ray{ { x, 9.0f, z }, d }, 0.1f, m.terreno));
                    }
                }
            }
        }
    }
}

TEST(TerrainTest, MirandoNaEmendaDeLadoTambemNao)
{
    // Aqui os dois lados da emenda discordam no arredondamento: um diz que o raio ainda esta acima,
    // e o outro que ele ja esta embaixo.
    for (unsigned s = 0; s < 20; ++s)
    {
        Morro m(s, 0.2f); // baixo: nada tapa o alvo
        for (int i = 0; i < 20000; ++i)
        {
            const float x = -2.0f + 0.7f * static_cast<float>(1 + i % 6);
            const float z = i % 3 == 0 ? -2.2f + 0.7f * static_cast<float>(1 + i % 5) : m.entre(-2.0f, 1.8f);
            const Vec3  alvo = { x, *heightAt(m.terreno, x, z), z };
            const Vec3  o = alvo + Vec3{ m.entre(-1.0f, 1.0f), 1.5f, m.entre(-1.0f, 1.0f) };
            const auto  hit = raycast(Ray{ o, alvo - o, 9.0f }, m.terreno);
            ASSERT_TRUE(hit) << s << " " << i;
            ASSERT_LT(length(hit->point - alvo), 2e-3f) << s << " " << i;
        }
    }
}

TEST(TerrainTest, QuemVemPorBaixoNaoBateNele)
{
    const std::vector<float> zeros(25, 0.0f);
    const Terrain            plano = { zeros, 5, 5, 1.0f, { -2.0f, 0.0f, -2.0f } };
    for (const float x: { 0.0f, 0.3f, 1.0f })
    {
        // De fora da grade, e subindo por dentro dela, bem numa linha de emenda ou longe de uma.
        const Ray sobe = { { x, -3.0f, -4.0f }, { 0.0f, 1.0f, 1.0f }, 9.0f };
        EXPECT_FALSE(raycast(sobe, plano));
        EXPECT_FALSE(sweep(sobe, 0.3f, plano));
    }
    // Num morro, mirando na emenda, onde o arredondamento poderia dizer que ele ja saiu e voltou.
    for (unsigned s = 0; s < 20; ++s)
    {
        Morro m(s, 0.2f);
        for (int i = 0; i < 5000; ++i)
        {
            const float x = -2.0f + 0.7f * static_cast<float>(1 + i % 6);
            const float z = m.entre(-2.1f, -0.5f);
            const Vec3  alvo = { x, *heightAt(m.terreno, x, z), z };
            const Vec3  o = { x + m.entre(-1.0f, 1.0f), -3.0f, m.entre(-3.5f, -2.3f) };
            ASSERT_FALSE(raycast(Ray{ o, alvo - o, 9.0f }, m.terreno)) << s << " " << i;
        }
    }
}

TEST(TerrainTest, PlanoRespondeComoUmaCaixa)
{
    const std::vector<float> zeros(21 * 21, 0.0f);
    const Terrain            plano = { zeros, 21, 21, 1.0f, { -10.0f, 0.0f, -10.0f } };
    const Aabb               caixa = { { -10.0f, -5.0f, -10.0f }, { 10.0f, 0.0f, 10.0f } };
    Morro                    sorte(3);
    for (int i = 0; i < 5000; ++i)
    {
        const Vec3  o = { sorte.entre(-6.0f, 6.0f), sorte.entre(1.1f, 4.0f), sorte.entre(-6.0f, 6.0f) };
        const Vec3  alvo = { sorte.entre(-8.0f, 8.0f), sorte.entre(-4.0f, 2.0f), sorte.entre(-8.0f, 8.0f) };
        const float raio = sorte.entre(0.0f, 1.0f);
        const auto  a = sweep(Ray{ o, alvo - o, 20.0f }, raio, plano);
        const auto  b = sweep(Ray{ o, alvo - o, 20.0f }, raio, caixa);
        if (b && std::max(std::fabs(b->point.x), std::fabs(b->point.z)) > 9.9f)
        {
            continue; // a beirada: a caixa tem parede ali, e o terreno nao
        }
        ASSERT_EQ(a.has_value(), b.has_value()) << i;
        if (a)
        {
            EXPECT_NEAR(a->distance, b->distance, 2e-4f);
            EXPECT_LT(length(a->normal - b->normal), 1e-3f);
            EXPECT_LT(length(a->point - b->point), 1e-3f);
        }
        const Capsule corpo = { o, alvo.y > 0.0f ? alvo : o, raio + 1.0f };
        const auto    ca = contact(corpo, plano);
        const auto    cb = contact(corpo, caixa);
        ASSERT_EQ(ca.has_value(), cb.has_value());
        if (ca && std::max(std::fabs(alvo.x), std::fabs(alvo.z)) < 7.0f)
        {
            EXPECT_NEAR(ca->depth, cb->depth, 1e-4f);
            EXPECT_LT(length(ca->normal - cb->normal), 1e-3f);
        }
    }
}

TEST(TerrainTest, NaListaOTerrenoRespondeComOsBlocos)
{
    const std::vector<float> zeros(9, 0.0f);
    const std::vector<Aabb>  caixas = { { { -0.5f, 0.0f, -0.5f }, { 0.5f, 1.0f, 0.5f } } };
    const Solids             lugar = { caixas, {}, { zeros, 3, 3, 4.0f, { -4.0f, 0.0f, -4.0f } } };

    EXPECT_FLOAT_EQ(raycast(Ray{ { 0.0f, 5.0f, 0.0f }, { 0.0f, -1.0f, 0.0f } }, lugar)->distance, 4.0f);
    EXPECT_FLOAT_EQ(raycast(Ray{ { 2.0f, 5.0f, 0.0f }, { 0.0f, -1.0f, 0.0f } }, lugar)->distance, 5.0f);
    EXPECT_FLOAT_EQ(sweep(Ray{ { 2.0f, 5.0f, 0.0f }, { 0.0f, -1.0f, 0.0f } }, 0.5f, lugar)->distance, 4.5f);
    // Descendo na diagonal, o corpo para no chao e segue de lado.
    const Vec3 andou = slide(standing({ 2.0f, 0.5f, 0.0f }, 1.8f, 0.4f), { 1.0f, -2.0f, 0.0f }, lugar);
    EXPECT_NEAR(andou.x, 1.0f, 1e-3f);
    EXPECT_NEAR(andou.y, -0.5f, 1e-3f);
}

TEST(TerrainTest, ForaDaGradeESemTerrenoNaoHaNada)
{
    Morro      m(1);
    const Vec3 cai = { 0.0f, -1.0f, 0.0f };
    EXPECT_FALSE(raycast(Ray{ { 9.0f, 5.0f, 0.0f }, cai }, m.terreno));
    EXPECT_FALSE(sweep(Ray{ { 9.0f, 5.0f, 0.0f }, cai }, 1.0f, m.terreno));
    EXPECT_FALSE(contact(Capsule{ { 9.0f, 0.0f, 0.0f }, { 9.0f, 1.0f, 0.0f }, 1.0f }, m.terreno));
    EXPECT_FALSE(heightAt(m.terreno, 9.0f, 0.0f));

    // Quem nasce embaixo dele esta dentro, por mais fundo que seja.
    EXPECT_FLOAT_EQ(raycast(Ray{ { 0.0f, -50.0f, 0.0f }, { 1.0f, 0.0f, 0.0f } }, m.terreno)->distance, 0.0f);
    EXPECT_FLOAT_EQ(sweep(Ray{ { 0.0f, -50.0f, 0.0f }, { 1.0f, 0.0f, 0.0f } }, 0.2f, m.terreno)->distance, 0.0f);
    EXPECT_TRUE(contact(Capsule{ { 0.0f, -50.0f, 0.0f }, { 0.0f, -49.0f, 0.0f }, 0.2f }, m.terreno));

    // Faltam alturas, uma linha so, ou nada: nao existe, em vez de ler fora da lista.
    for (Terrain ruim: { Terrain{}, Terrain{ std::span<const float>(m.alturas).first(10), 8, 7 }, Terrain{ m.alturas, 8, 1 },
                         Terrain{ m.alturas, 8, 7, 0.0f } })
    {
        EXPECT_TRUE(ruim.empty());
        EXPECT_FALSE(raycast(Ray{ { 0.0f, 5.0f, 0.0f }, cai }, ruim));
        EXPECT_FALSE(sweep(Ray{ { 0.0f, 5.0f, 0.0f }, cai }, 1.0f, ruim));
        EXPECT_FALSE(contact(Capsule{ {}, {}, 1.0f }, ruim));
    }
}

} // namespace
