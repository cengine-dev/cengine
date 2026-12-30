#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

#include <cengine/collision3d/Carry.hpp>
#include <cengine/collision3d/Contact.hpp>
#include <cengine/collision3d/Walk.hpp>

// O chao que se move.

namespace {

using namespace cengine::collision3d;
using namespace cengine::math3d;

constexpr float kDt = 1.0f / 60.0f;
constexpr float kRaio = 0.4f;
constexpr float kAltura = 1.8f;
constexpr float kDegrau = 0.35f;
constexpr float kGrau = 0.0174532925f;

/// Um lugar em que alguns blocos andam, e um corpo nele, na ordem que o `Carry.hpp` manda.
struct Lugar
{
    std::vector<Aabb>  retas = {};
    std::vector<Obb>   giradas = {};
    std::vector<Mover> anda = {};

    Vec3  pes = {};
    float queda = 0.0f;
    bool  noChao = false;
    Ride  levado = {};

    [[nodiscard]] Solids solidos() const { return { retas, giradas }; }

    void passo(const Vec3& v = {}, const bool leva = true)
    {
        levado = leva ? carry(standing(pes, kAltura, kRaio), solidos(), anda) : Ride{};
        pes = pes + levado.displacement;
        for (const Mover& m: anda)
        {
            if (m.turned)
            {
                giradas[m.box].center = giradas[m.box].center + m.by;
            }
            else
            {
                retas[m.box] = { retas[m.box].min + m.by, retas[m.box].max + m.by };
            }
        }
        queda -= 20.0f * kDt;
        const Walk w = walk(standing(pes, kAltura, kRaio), { v.x, queda, v.z }, kDt, solidos(), kDegrau);
        pes = pes + w.displacement;
        queda = w.verticalVelocity;
        noChao = w.grounded;
    }

    /// Quanto o corpo esta dentro do que nao anda.
    [[nodiscard]] float invasao() const
    {
        float      pior = 0.0f;
        const auto olhar = [&](const auto& blocos, const bool girados) {
            for (std::size_t i = 0; i < blocos.size(); ++i)
            {
                const bool parado = std::ranges::none_of(anda, [&](const Mover& m) { return m.box == i && m.turned == girados; });
                const auto c = parado ? contact(standing(pes, kAltura, kRaio), blocos[i]) : std::nullopt;
                pior = std::max(pior, c ? c->depth : 0.0f);
            }
        };
        olhar(retas, false);
        olhar(giradas, true);
        return pior;
    }
};

const Aabb kPlataforma = { { -1.0f, -0.4f, -1.0f }, { 1.0f, 0.0f, 1.0f } };

} // namespace

TEST(CarryTest, QuemEstaParadoVaiJuntoParaQualquerLadoEDepressa)
{
    for (const Vec3 v: { Vec3{ 0, 2, 0 }, Vec3{ 0, 8, 0 }, Vec3{ 0, -2, 0 }, Vec3{ 0, -8, 0 }, Vec3{ 0, -30, 0 }, Vec3{ 2, 0, 0 },
                         Vec3{ -30, 0, 9 }, Vec3{ 5, 5, 5 }, Vec3{ 5, -5, -5 } })
    {
        for (const float beirada: { 0.0f, 0.9f, 1.15f })
        {
            Lugar l{ .retas = { kPlataforma }, .anda = { { .by = v * kDt } }, .pes = { beirada, 0.0f, 0.0f } };
            for (int i = 0; i < 60; ++i)
            {
                l.passo();
                ASSERT_TRUE(l.noChao) << v.x << ' ' << v.y << ", passo " << i;
                ASSERT_EQ(l.levado.on, 0u);
                const Vec3 emCima = l.pes - (l.retas[0].min - kPlataforma.min);
                ASSERT_LT(length(emCima - Vec3{ beirada, 0.0f, 0.0f }), 1e-3f) << v.x << ' ' << v.y << ", passo " << i;
            }
        }
    }
}

// O que se conserta: sem o `carry`, o chao que desce deixa o corpo no ar, e o que vai para o
// lado sai de baixo dele.
TEST(CarryTest, SemElaOCorpoFicaParaTras)
{
    for (const Vec3 v: { Vec3{ 0, -8, 0 }, Vec3{ 2, 0, 0 } })
    {
        Lugar l{ .retas = { kPlataforma }, .anda = { { .by = v * kDt } } };
        for (int i = 0; i < 60; ++i)
        {
            l.passo({}, false);
        }
        EXPECT_FALSE(l.noChao);
    }
}

// A regra toda numa frase: andar num barco e andar em terra, mais o que o barco andou.
// O barco tem caixas, degrau, rampa e muro torto, e tudo anda junto.
TEST(CarryTest, AndarNumBarcoEComoEmTerra)
{
    std::mt19937 sorte(11);
    const auto   entre = [&](const float a, const float b) { return std::uniform_real_distribution<float>(a, b)(sorte); };
    int comparados = 0;
    for (int barco = 0; barco < 40; ++barco)
    {
        Lugar terra{ .retas = { { { -6, -1, -6 }, { 6, 0, 6 } } }, .pes = { entre(-1, 1), 0.0f, entre(-1, 1) } };
        for (int i = 0; i < 8; ++i)
        {
            const float a = static_cast<float>(i) * 45.0f * kGrau;
            const Vec3  onde = { std::cos(a) * 3.5f, 0.0f, std::sin(a) * 3.5f };
            const Vec3  meia = { entre(0.4f, 1.0f), entre(0.1f, 1.2f), entre(0.4f, 1.0f) };
            if (i % 2 == 0)
            {
                terra.retas.push_back({ onde - meia, onde + meia });
            }
            else
            {
                terra.giradas.push_back({ onde, { 1.0f, 0.3f, 1.0f },
                                          fromAxisAngle({ 0, 1, 0 }, entre(0, 6)) * fromAxisAngle({ 1, 0, 0 }, entre(0, 35) * kGrau) });
            }
        }
        Lugar      mar = terra;
        const Vec3 v = Vec3{ entre(-4, 4), entre(-3, 3), entre(-4, 4) } * kDt;
        for (std::size_t i = 0; i < mar.retas.size(); ++i)
        {
            mar.anda.push_back({ .box = i, .by = v });
        }
        for (std::size_t i = 0; i < mar.giradas.size(); ++i)
        {
            mar.anda.push_back({ .box = i, .by = v, .turned = true });
        }
        Vec3 rumo = {};
        for (int i = 0; i < 240; ++i)
        {
            if (i % 40 == 0)
            {
                const float a = entre(0, 6.28f);
                rumo = Vec3{ std::cos(a), 0.0f, std::sin(a) } * 4.0f;
            }
            terra.passo(rumo);
            mar.passo(rumo);
            // Escorregar numa quina aumenta qualquer arredondamento: daqui em diante compara-se de novo do zero.
            const Vec3 emTerra = mar.pes - v * static_cast<float>(i + 1);
            if (mar.levado.on) // no ar ninguem e levado, e nao ha o que comparar
            {
                ASSERT_LT(length(emTerra - terra.pes), 5e-3f) << "barco " << barco << ", passo " << i;
                ++comparados;
            }
            mar.pes = terra.pes + v * static_cast<float>(i + 1);
            mar.queda = terra.queda;
            mar.noChao = terra.noChao;
        }
    }
    EXPECT_GT(comparados, 40 * 240 / 2); // os outros passos sao de quem saiu pela borda
}

TEST(CarryTest, AParedeSeguraEOChaoPassaPorBaixo)
{
    // Uma esteira de 10 m, e uma parede parada acima dela.
    Lugar l{ .retas = { { { -5, -0.4f, -1 }, { 5, 0, 1 } }, { { 1, 0.1f, -2 }, { 1.05f, 3, 2 } } },
             .anda = { { .by = { 3.0f * kDt, 0, 0 } } } };
    for (int i = 0; i < 90; ++i)
    {
        l.passo();
        ASSERT_TRUE(l.noChao);
        ASSERT_LT(l.invasao(), 5e-3f);
    }
    EXPECT_NEAR(l.pes.x, 1.0f - kRaio, 1e-2f);
    // E tao depressa que passaria por ela num passo so.
    l.pes = {};
    l.retas[0] = { { -5, -0.4f, -1 }, { 5, 0, 1 } };
    l.anda[0].by = { 4.0f, 0, 0 };
    l.passo();
    EXPECT_NEAR(l.pes.x, 1.0f - kRaio, 1e-2f);
}

TEST(CarryTest, OElevadorQueDesceEntregaOCorpoAoChao)
{
    // Desce por um buraco ate ficar rente ao chao, e um pouco alem.
    Lugar l{ .retas = { { { -1, 2.6f, -1 }, { 1, 3, 1 } }, { { -9, -1, -9 }, { 9, 0, 9 } } },
             .anda = { { .by = { 0, -2.0f * kDt, 0 } } }, .pes = { 0, 3, 0 } };
    for (int i = 0; i < 120; ++i)
    {
        l.passo();
        ASSERT_TRUE(l.noChao) << i;
        ASSERT_LT(l.invasao(), 5e-3f) << i;
    }
    EXPECT_NEAR(l.pes.y, 0.0f, 5e-3f);
    EXPECT_FALSE(l.levado.on);
}

TEST(CarryTest, DeUmaPlataformaParaAOutra)
{
    // Lado a lado, cada uma para um lado: leva a que esta sob o centro.
    Lugar l{ .retas = { { { -9, -0.4f, -2 }, { 9, 0, 0 } }, { { -9, -0.4f, 0 }, { 9, 0, 2 } } },
             .anda = { { .box = 0, .by = { -kDt, 0, 0 } }, { .box = 1, .by = { kDt, 0, 0 } } },
             .pes = { 0, 0, -1 } };
    while (l.pes.z < 1.0f)
    {
        const float antes = l.pes.z;
        l.passo({ 0, 0, 2 });
        ASSERT_TRUE(l.noChao);
        if (std::fabs(antes) > 0.01f)
        {
            ASSERT_EQ(l.levado.on, antes < 0.0f ? 0u : 1u) << antes;
        }
    }
}

TEST(CarryTest, EntreOParadoEOQueAnda)
{
    const std::vector<Aabb> piso = { { { -5, -1, -5 }, { 0, 0, 5 } }, { { 0, -1, -5 }, { 5, 0, 5 } } }; // o segundo anda
    const auto              em = [&](const float x, const Vec3& by) {
        const Mover m[] = { { .box = 1, .by = by } };
        return carry(standing({ x, 0, 0 }, kAltura, kRaio), piso, m);
    };
    EXPECT_TRUE(em(0.1f, { 0, 0, 1 }).on);
    EXPECT_FALSE(em(-0.1f, { 0, 0, 1 }).on); // o centro esta no parado
    EXPECT_TRUE(em(-0.1f, { 0, 0.05f, 0 }).on); // subindo, e ele que passa a apoiar
    EXPECT_FALSE(em(0.1f, { 0, -0.05f, 0 }).on); // descendo, sobra o parado
    EXPECT_FALSE(em(-0.3f, { 0, 0.05f, 0 }).on); // longe demais para apoiar
    EXPECT_TRUE(em(0.3f, { 0, -0.05f, 0 }).on);
}

TEST(CarryTest, ARampaQueAndaLeva)
{
    const Quat q = fromAxisAngle({ 1, 0, 0 }, -25.0f * kGrau);
    for (const Vec3 v: { Vec3{ 3, 0, 0 }, Vec3{ 0, 0, 3 }, Vec3{ 0, 0, -3 }, Vec3{ 0, -4, 0 }, Vec3{ 0, 4, 0 } })
    {
        Lugar l{ .giradas = { { {}, { 2, 0.2f, 3 }, q } }, .anda = { { .turned = true } }, .pes = { 0, 0.4f, 0 } };
        for (int i = 0; i < 20; ++i)
        {
            l.passo(); // assenta
        }
        l.anda[0].by = v * kDt;
        const Vec3 emCima = l.pes - l.giradas[0].center;
        for (int i = 0; i < 60; ++i)
        {
            l.passo();
            ASSERT_TRUE(l.noChao) << v.x << " " << v.y << " " << v.z << ", passo " << i << " levado " << l.levado.on.has_value();
            ASSERT_LT(length(l.pes - l.giradas[0].center - emCima), 2e-3f) << v.x << ' ' << v.y << ' ' << v.z << ", passo " << i;
        }
    }
    // Ingreme demais nao e chao.
    const std::vector<Obb> ingreme = { { {}, { 2, 0.2f, 3 }, fromAxisAngle({ 1, 0, 0 }, -60.0f * kGrau) } };
    const Mover            m[] = { { .by = { 1, 0, 0 }, .turned = true } };
    EXPECT_FALSE(carry(standing({ 0, 0.8f, 0 }, kAltura, kRaio), { std::vector<Aabb>{}, ingreme }, m).on);
}

TEST(CarryTest, SoLevaQuemEstaEmCima)
{
    const std::vector<Aabb> piso = { kPlataforma };
    const Mover             m[] = { { .by = { 1, 0, 0 } } };
    const auto              leva = [&](const Vec3& pes) { return carry(standing(pes, kAltura, kRaio), piso, m).on.has_value(); };
    EXPECT_TRUE(leva({}));
    EXPECT_FALSE(leva({ 0, 0.1f, 0 }));               // no ar
    EXPECT_FALSE(leva({ 1.0f + kRaio, -1.0f, 0 }));   // ao lado
    EXPECT_FALSE(leva({ 0, -0.4f - kAltura, 0 }));    // embaixo
    EXPECT_FALSE(leva({ 1.0f + kRaio * 0.6f, 0, 0 })); // na quina, ja caindo

    // Pedido sem sentido nao leva ninguem.
    EXPECT_FALSE(carry(standing({}, kAltura, kRaio), piso, {}).on);
    const Mover fora[] = { { .box = 9, .by = { 1, 0, 0 } }, { .by = { INFINITY, 0, 0 } }, { .by = { 1, 0, 0 }, .turned = true } };
    EXPECT_FALSE(carry(standing({}, kAltura, kRaio), piso, fora).on);
    EXPECT_FALSE(carry(standing({}, kAltura, 0.0f), piso, m).on);
}

TEST(CarryTest, LevadoPorQualquerLugarNuncaEntraNoQueEParado)
{
    std::mt19937 sorte(5);
    const auto   entre = [&](const float a, const float b) { return std::uniform_real_distribution<float>(a, b)(sorte); };
    int          levados = 0;
    for (int mundo = 0; mundo < 60; ++mundo)
    {
        // Uma esteira larga, sempre no mesmo lugar, e blocos parados por cima dela.
        Lugar l{ .retas = { { { -500, -0.4f, -500 }, { 500, 0, 500 } } } };
        for (int i = 0; i < 14; ++i)
        {
            const Vec3 onde = { entre(-7, 7), 1.1f, entre(-7, 7) };
            if (std::hypot(onde.x, onde.z) < 2.0f)
            {
                continue;
            }
            if (i % 2)
            {
                l.retas.push_back({ onde - Vec3{ entre(0.1f, 1), 1, entre(0.1f, 1) }, onde + Vec3{ entre(0.1f, 1), 1, entre(0.1f, 1) } });
            }
            else
            {
                l.giradas.push_back({ onde, { entre(0.1f, 1), 1, entre(0.1f, 1) }, fromAxisAngle({ 0, 1, 0 }, entre(0, 3)) });
            }
        }
        l.anda = { {} };
        for (int i = 0; i < 300; ++i)
        {
            if (i % 50 == 0)
            {
                const float a = entre(0, 6.28f);
                l.anda[0].by = Vec3{ std::cos(a), 0, std::sin(a) } * (entre(1, 20) * kDt);
            }
            l.passo();
            levados += l.levado.on.has_value();
            ASSERT_TRUE(l.noChao) << "mundo " << mundo << ", passo " << i;
            ASSERT_NEAR(l.pes.y, 0.0f, 5e-3f) << "mundo " << mundo << ", passo " << i;
            ASSERT_LT(l.invasao(), 5e-3f) << "mundo " << mundo << ", passo " << i;
        }
    }
    EXPECT_EQ(levados, 60 * 300);
}
