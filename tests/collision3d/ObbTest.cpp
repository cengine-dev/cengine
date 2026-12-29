#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <optional>
#include <random>
#include <vector>

#include <cengine/collision3d/Contact.hpp>
#include <cengine/collision3d/Slide.hpp>
#include <cengine/collision3d/Sweep.hpp>

// O bloco girado responde certo se: (1) sem giro, ou com 90 graus, responde como a `Aabb`,
// que ja e conferida por forca bruta; e (2) girar o mundo inteiro gira a resposta junto. As
// duas juntas nao deixam sobrar caso.

namespace {

using namespace cengine::collision3d;
using namespace cengine::math3d;

constexpr float kQuarto = 1.57079633f;
constexpr Vec3  kY = { 0.0f, 1.0f, 0.0f };

struct Sorteio
{
    std::mt19937 gerador{ 7 };

    float entre(const float a, const float b) { return std::uniform_real_distribution<float>(a, b)(gerador); }
    Vec3  ponto(const float r) { return { entre(-r, r), entre(-r, r), entre(-r, r) }; }
    Quat  giro() { return fromAxisAngle(ponto(1.0f), entre(0.0f, 6.0f)); }
    Vec3  metade() { return { entre(0.1f, 1.5f), entre(0.1f, 1.5f), entre(0.1f, 1.5f) }; }
    /// De longe, mirando perto de `alvo`.
    Ray raio(const Vec3& alvo)
    {
        const Vec3 de = ponto(5.0f);
        return { de, alvo + ponto(1.0f) - de, 20.0f };
    }
    Obb   bloco(const float longe) { return { ponto(longe), metade(), giro() }; }
};

void perto(const Vec3& a, const Vec3& b, const float folga)
{
    EXPECT_NEAR(a.x, b.x, folga);
    EXPECT_NEAR(a.y, b.y, folga);
    EXPECT_NEAR(a.z, b.z, folga);
}

void iguais(const std::optional<RayHit>& a, const std::optional<RayHit>& b)
{
    ASSERT_EQ(a.has_value(), b.has_value());
    if (a)
    {
        EXPECT_NEAR(a->distance, b->distance, 2e-3f);
        perto(a->point, b->point, 2e-3f);
    }
}

Obb deitada(const Aabb& b) { return { (b.min + b.max) * 0.5f, (b.max - b.min) * 0.5f, {} }; }

} // namespace

TEST(Obb3dTest, SemGiroOuComNoventaGrausRespondeComoACaixaReta)
{
    Sorteio s;
    int     tocaram = 0;
    int     acertaram = 0;
    for (int i = 0; i < 4000; ++i)
    {
        const Vec3 meio = s.ponto(2.0f);
        const Vec3 h = s.metade();
        const Aabb reta = { meio - h, meio + h };
        const Obb  deLado = { meio, { h.z, h.y, h.x }, fromAxisAngle(kY, kQuarto) }; // a mesma caixa
        const Capsule corpo = { s.ponto(2.0f), s.ponto(2.0f), s.entre(0.1f, 0.6f) };
        const Ray     raio = s.raio(meio);
        for (const Obb& girada: { deitada(reta), deLado })
        {
            const auto a = contact(corpo, reta);
            const auto b = contact(corpo, girada);
            // Quem so roca pode cair de um lado ou do outro, pelo arredondamento.
            if ((a && a->depth > 1e-4f) || (b && b->depth > 1e-4f))
            {
                ASSERT_TRUE(a && b);
                EXPECT_NEAR(a->depth, b->depth, 1e-3f);
                ++tocaram;
            }
            iguais(raycast(raio, reta), raycast(raio, girada));
            iguais(sweep(raio, 0.3f, reta), sweep(raio, 0.3f, girada));
            acertaram += raycast(raio, girada).has_value();
        }
    }
    EXPECT_GT(tocaram, 1000);
    EXPECT_GT(acertaram, 500);
}

TEST(Obb3dTest, GirarOMundoInteiroGiraAResposta)
{
    Sorteio s;
    int     tocaram = 0;
    int     acertaram = 0;
    for (int i = 0; i < 4000; ++i)
    {
        const Vec3 h = s.metade();
        const Aabb reta = { -h, h };
        const Quat q = s.giro();
        const Vec3 longe = s.ponto(10.0f);
        const Obb  girada = { longe, h, q };
        const auto levar = [&](const Vec3& p) { return longe + rotate(q, p); };

        const Capsule corpo = { s.ponto(2.0f), s.ponto(2.0f), s.entre(0.1f, 0.6f) };
        const auto    a = contact(corpo, reta);
        const auto    b = contact(Capsule{ levar(corpo.a), levar(corpo.b), corpo.radius }, girada);
        if ((a && a->depth > 1e-4f) || (b && b->depth > 1e-4f))
        {
            ASSERT_TRUE(a && b);
            EXPECT_NEAR(a->depth, b->depth, 1e-3f);
            ++tocaram;
        }

        const Ray raio = s.raio({});
        const Ray levado = { levar(raio.origin), rotate(q, raio.direction), raio.maxDistance };
        for (const float grossura: { 0.0f, 0.3f })
        {
            auto esperado = sweep(raio, grossura, reta);
            if (esperado)
            {
                esperado->point = levar(esperado->point);
                ++acertaram;
            }
            iguais(esperado, sweep(levado, grossura, girada));
        }
    }
    EXPECT_GT(tocaram, 1000);
    EXPECT_GT(acertaram, 500);
}

TEST(Obb3dTest, OEmpurraoSoltaEANormalSaiDoBloco)
{
    Sorteio s;
    int     tocaram = 0;
    for (int i = 0; i < 4000; ++i)
    {
        const Obb     bloco = s.bloco(1.0f);
        const Capsule corpo = standing(s.ponto(1.5f), 1.8f, 0.4f);
        const auto    c = contact(corpo, bloco);
        if (!c)
        {
            continue;
        }
        ++tocaram;
        EXPECT_NEAR(length(c->normal), 1.0f, 1e-4f);
        const Vec3 fora = c->normal * (c->depth + 1e-3f);
        EXPECT_FALSE(contact(Capsule{ corpo.a + fora, corpo.b + fora, corpo.radius }, bloco));
    }
    EXPECT_GT(tocaram, 1000);
}

TEST(Obb3dTest, NumMuroNaDiagonalABolaEncostaNaFaceDele)
{
    // Um muro a 45 graus, com a face a 0,1 do meio. A bola vem por +X.
    const Obb  muro = { { 0.0f, 1.0f, 0.0f }, { 5.0f, 1.0f, 0.1f }, fromAxisAngle(kY, kQuarto * 0.5f) };
    const auto toque = sweep({ { -5.0f, 1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f } }, 0.3f, muro);
    ASSERT_TRUE(toque);
    const float raiz = std::sqrt(0.5f);
    EXPECT_NEAR(toque->distance, 5.0f - 0.4f / raiz, 1e-3f);
    perto(toque->normal, { -raiz, 0.0f, -raiz }, 1e-3f);
}

TEST(Obb3dTest, ALugarInteiroRespondeAMaisProximaENoEmpateAReta)
{
    const std::vector<Aabb> retas = { { { 2.0f, -1.0f, -1.0f }, { 3.0f, 1.0f, 1.0f } } };
    const std::vector<Obb>  giradas = { { { 5.0f, 0.0f, 0.0f }, { 0.5f, 0.5f, 0.5f }, fromAxisAngle(kY, 0.6f) },
                                        { { 1.0f, 0.0f, 0.0f }, { 0.1f, 1.0f, 1.0f }, fromAxisAngle({ 0.0f, 0.0f, 1.0f }, 0.3f) } };
    const Ray raio = { {}, { 1.0f, 0.0f, 0.0f } };
    const Solids tudo = { retas, giradas };
    for (const float r: { 0.0f, 0.2f })
    {
        iguais(sweep(raio, r, tudo), sweep(raio, r, giradas[1]));
        iguais(sweep(raio, r, Solids{ retas, std::span(giradas).first(1) }), sweep(raio, r, retas[0]));
        iguais(sweep(raio, r, Solids{ std::vector<Aabb>{}, std::span(giradas).first(1) }), sweep(raio, r, giradas[0]));
    }
    EXPECT_FALSE(raycast(raio, Solids{}));

    // As duas na mesma distancia: a normal diz qual respondeu.
    const std::vector<Obb> tombada = { { { 2.5f, 0.0f, 0.0f }, { 0.5f, 2.0f, 2.0f }, fromAxisAngle({ 1.0f, 0.0f, 0.0f }, 0.5f) } };
    const auto             empate = raycast(raio, Solids{ retas, tombada });
    ASSERT_TRUE(empate);
    EXPECT_EQ(empate->normal.x, -1.0f);
}

TEST(Obb3dTest, DeslizaAoLongoDoMuroNaDiagonal)
{
    const std::vector<Obb> muro = { { { 0.0f, 1.0f, 0.0f }, { 20.0f, 1.0f, 0.1f }, fromAxisAngle(kY, kQuarto * 0.5f) } };
    const Solids           lugar = { std::vector<Aabb>{}, muro };
    const Capsule          corpo = standing({ -2.0f, 0.0f, 0.0f }, 1.8f, 0.4f);
    const Vec3             andou = slide(corpo, { 6.0f, 0.0f, 0.0f }, lugar);
    // Do que sobra ao encostar, fica o que corre ao longo do muro: metade em cada eixo.
    const float ate = 2.0f - 0.5f / std::sqrt(0.5f);
    EXPECT_NEAR(andou.x, ate + (6.0f - ate) * 0.5f, 0.02f);
    EXPECT_NEAR(andou.z, -(6.0f - ate) * 0.5f, 0.02f);
    EXPECT_NEAR(andou.y, 0.0f, 1e-4f); // muro em pe nao levanta ninguem
}

TEST(Obb3dTest, PasseioEntreBlocosTortosNuncaEntraEmNadaNemAtravessa)
{
    Sorteio s;
    for (int mundo = 0; mundo < 30; ++mundo)
    {
        // Uma sala girada inteira: as paredes sao blocos, e os obstaculos tambem.
        const Quat       q = s.giro();
        std::vector<Obb> blocos;
        for (const Vec3& lado: { Vec3{ 1.0f, 0.0f, 0.0f }, Vec3{ 0.0f, 1.0f, 0.0f }, Vec3{ 0.0f, 0.0f, 1.0f } })
        {
            const Vec3 fina = { lado.x > 0.0f ? 0.01f : 6.0f, lado.y > 0.0f ? 0.01f : 6.0f, lado.z > 0.0f ? 0.01f : 6.0f };
            blocos.push_back({ rotate(q, lado * 5.0f), fina, q });
            blocos.push_back({ rotate(q, lado * -5.0f), fina, q });
        }
        for (int i = 0; i < 6; ++i)
        {
            Obb b = s.bloco(4.0f);
            if (length(b.center) > 3.2f) // o meio fica livre, para nascer
            {
                blocos.push_back(b);
            }
        }
        const Solids lugar = { std::vector<Aabb>{}, blocos };
        Capsule      corpo = { { 0.0f, -0.3f, 0.0f }, { 0.0f, 0.3f, 0.0f }, 0.3f };
        const Vec3   inicio = slide(corpo, {}, lugar);
        corpo = { corpo.a + inicio, corpo.b + inicio, corpo.radius };
        for (int passo = 0; passo < 200; ++passo)
        {
            const Vec3 d = slide(corpo, s.ponto(passo % 10 == 0 ? 40.0f : 0.5f), lugar);
            corpo = { corpo.a + d, corpo.b + d, corpo.radius };
            for (const Obb& b: blocos)
            {
                const auto c = contact(corpo, b);
                ASSERT_LT(c ? c->depth : 0.0f, 1e-3f) << "mundo " << mundo << ", passo " << passo;
            }
            const Vec3 dentro = rotate({ -q.x, -q.y, -q.z, q.w }, corpo.a);
            ASSERT_LT(std::max({ std::fabs(dentro.x), std::fabs(dentro.y), std::fabs(dentro.z) }), 5.0f) << "saiu da sala";
        }
    }
}
