#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <vector>

#include <cengine/collision3d/Feet.hpp>
#include <cengine/collision3d/Raycast.hpp>
#include <cengine/collision3d/Walk.hpp>
#include <cengine/math3d/Limb.hpp>

// Os pes no chao torto (task 68). A regua e a sola: depois de dobrar a perna, as quatro quinas dela nao podem entrar
// no chao, e uma tem de encostar.

namespace {

using namespace cengine::collision3d;
using namespace cengine::math3d;

constexpr float kGrau = 0.0174532925f;
constexpr float kDt = 1.0f / 60.0f;
constexpr float kQuadril = 0.80f, kOsso = 0.36f, kTornozelo = 0.08f; // o boneco do diorama
constexpr Aabb  kPiso = { { -20.0f, -1.0f, -20.0f }, { 20.0f, 0.0f, 20.0f } };

struct Lugar
{
    std::vector<Aabb>  caixas;
    std::vector<Obb>   tortas;
    std::vector<float> alturas;
    int                pontos = 0;

    [[nodiscard]] Solids so() const
    {
        return { caixas, tortas, pontos > 0 ? Terrain{ alturas, pontos, pontos, 0.5f, { -15.0f, 0.0f, -15.0f } } : Terrain{} };
    }
};

Lugar rampa(const float graus)
{
    Obb r{ .half = { 6.0f, 0.5f, 6.0f }, .rotation = fromAxisAngle({ 1.0f, 0.0f, 0.0f }, -graus * kGrau) };
    r.center = rotate(r.rotation, { 0.0f, -0.5f, 0.0f });
    return { .caixas = {}, .tortas = { r }, .alturas = {} };
}

Lugar escada()
{
    Lugar l{ .caixas = { kPiso }, .tortas = {}, .alturas = {} };
    for (int i = 0; i < 10; ++i)
    {
        const float z = static_cast<float>(i) * 0.35f;
        l.caixas.push_back({ { -3.0f, 0.0f, z }, { 3.0f, 0.18f * static_cast<float>(i + 1), i == 9 ? 9.0f : z + 0.35f } });
    }
    return l;
}

Lugar morro()
{
    Lugar l{ .caixas = {}, .tortas = {}, .alturas = {}, .pontos = 61 };
    for (int j = 0; j < 61; ++j)
    {
        for (int i = 0; i < 61; ++i)
        {
            l.alturas.push_back(1.2f * std::sin(static_cast<float>(i) * 0.25f) * std::cos(static_cast<float>(j) * 0.3f));
        }
    }
    return l;
}

Vec3 frenteDe(const float giro) { return { std::sin(giro), 0.0f, std::cos(giro) }; }
Vec3 ladoDe(const Vec3& frente) { return cross({ 0.0f, 1.0f, 0.0f }, frente); }

/// Em pe, com as pernas esticadas.
std::array<Leg, 2> emPe(const Vec3& pes, const Vec3& frente)
{
    std::array<Leg, 2> r;
    for (int i = 0; i < 2; ++i)
    {
        const Vec3 base = pes + ladoDe(frente) * (i == 0 ? -0.13f : 0.13f);
        r[static_cast<std::size_t>(i)] = { base + Vec3{ 0.0f, kQuadril, 0.0f }, base + Vec3{ 0.0f, kTornozelo, 0.0f }, 2.0f * kOsso };
    }
    return r;
}

struct Sola
{
    float entra = 0.0f; ///< a quina que mais entrou
    float folga = 9.0f; ///< da mais proxima ao chao
};

/// Dobra a perna como quem desenha, e mede a sola.
Sola medir(const Leg& perna, const Feet::Pose& pose, const std::size_t qual, const Vec3& frente, const Solids& lugar)
{
    const Vec3 quadril = perna.hip + Vec3{ 0.0f, pose.drop, 0.0f };
    const auto b = bend(quadril, quadril - Vec3{ 0.0f, kOsso, 0.0f }, quadril - Vec3{ 0.0f, 2.0f * kOsso, 0.0f }, pose.feet[qual].ankle, frente);
    Sola       r;
    for (const float a: { -0.10f, 0.0f, 0.20f })
    {
        for (const float l: { -0.09f, 0.09f })
        {
            const Vec3 q = b.end + rotate(pose.feet[qual].tilt, frente * a + ladoDe(frente) * l - Vec3{ 0.0f, kTornozelo, 0.0f });
            const auto chao = raycast(Ray{ { q.x, b.end.y + 0.30f, q.z }, { 0.0f, -1.0f, 0.0f }, 3.0f }, lugar);
            if (chao)
            {
                r.entra = std::max(r.entra, chao->point.y - q.y);
                r.folga = std::min(r.folga, q.y - chao->point.y);
            }
        }
    }
    return r;
}

/// Solta o corpo ali e espera ele parar. O `walk` e quem diz onde ele fica.
Vec3 pousado(const Lugar& lugar, const float x, const float z)
{
    Vec3  pes = { x, 6.0f, z };
    float queda = 0.0f;
    for (int i = 0; i < 240; ++i)
    {
        queda -= 20.0f * kDt;
        const Walk w = walk(standing(pes, 1.8f, 0.4f), { 0.0f, queda, 0.0f }, kDt, lugar.so(), 0.35f, 0.9f);
        pes = pes + w.displacement;
        queda = w.verticalVelocity;
    }
    return pes;
}

TEST(FeetTest, NoPlanoNadaMuda)
{
    const std::vector<Aabb> piso = { kPiso };
    std::mt19937            motor{ 68 };
    std::uniform_real_distribution<float> s(-0.4f, 0.4f);
    Feet                    pes;
    for (int i = 0; i < 2000; ++i)
    {
        auto pernas = emPe({ s(motor) * 9.0f, 0.0f, s(motor) * 9.0f }, frenteDe(s(motor) * 8.0f));
        for (Leg& p: pernas)
        {
            p.hip.y -= 0.07f;
            p.ankle = p.ankle + Vec3{ s(motor) * 0.5f, 0.15f + s(motor) * 0.3f, s(motor) * 0.5f };
        }
        const auto pose = pes.plant(pernas, { 0.0f, 0.0f, 1.0f }, 0.0f, piso, kDt);
        ASSERT_EQ(pose.drop, 0.0f) << i;
        for (std::size_t k = 0; k < 2; ++k)
        {
            ASSERT_LT(length(pose.feet[k].ankle - pernas[k].ankle), 1e-5f) << i;
            ASSERT_EQ(pose.feet[k].tilt.w, 1.0f) << i;
            ASSERT_TRUE(pose.feet[k].ground);
        }
    }
}

TEST(FeetTest, ParadoEmQualquerLugarASolaEncostaENaoEntra)
{
    const std::pair<const char*, Lugar> lugares[] = {
        { "rampa de 20", rampa(20.0f) }, { "rampa de 30", rampa(30.0f) }, { "rampa de 40", rampa(40.0f) }, { "escada", escada() }, { "morro", morro() }
    };
    std::mt19937                          motor{ 7 };
    std::uniform_real_distribution<float> s(-1.0f, 1.0f);
    for (const auto& [nome, lugar]: lugares)
    {
        for (int i = 0; i < 150; ++i)
        {
            const float x = 2.0f * s(motor), z = 1.5f + 1.2f * s(motor);
            const Vec3  corpo = pousado(lugar, x, z), frente = frenteDe(3.14f * s(motor));
            const auto  pernas = emPe(corpo, frente);
            Feet        pes;
            const auto  pose = pes.plant(pernas, frente, corpo.y, lugar.so(), kDt);
            ASSERT_LE(pose.drop, 0.0f);
            for (std::size_t k = 0; k < 2; ++k)
            {
                const Sola m = medir(pernas[k], pose, k, frente, lugar.so());
                ASSERT_LT(m.entra, 0.02f) << nome << " " << i;
                ASSERT_LT(m.folga, 0.02f) << nome << " " << i;
            }
        }
    }
}

TEST(FeetTest, SubindoARampaOPeQueApoiaFicaNela)
{
    // O pe apoiado nao sai do lugar no mundo, e o corpo passa por cima dele.
    const Lugar lugar = rampa(20.0f);
    const Vec3  frente = { 0.0f, 0.0f, 1.0f };
    const float sobe = std::tan(20.0f * kGrau);
    Feet        pes;
    for (int i = 0; i <= 14; ++i) // o quanto ele fica plantado no andar do boneco
    {
        const float z = -0.3f + 0.03f * static_cast<float>(i);
        const Vec3  corpo = { 0.0f, z * sobe + 0.03f, z };
        auto        pernas = emPe(corpo, frente);
        pernas[0].hip.y = pernas[1].hip.y -= 0.07f;
        pernas[0].ankle.z = 0.0f;
        const auto pose = pes.plant(pernas, frente, corpo.y, lugar.so(), kDt);
        const Sola m = medir(pernas[0], pose, 0, frente, lugar.so());
        ASSERT_LT(m.entra, 0.02f) << i;
        ASSERT_LT(m.folga, 0.02f) << i;
    }
}

TEST(FeetTest, NaLadeiraOPeAcompanhaSemAtraso)
{
    // O corpo parado e um pe que corre: o que ele acha e o mesmo de quem chegou agora.
    const Lugar lugar = rampa(30.0f);
    const Vec3  frente = { 0.0f, 0.0f, 1.0f };
    Feet        pes;
    for (int i = 0; i < 25; ++i)
    {
        auto pernas = emPe({}, frente);
        pernas[0].ankle.z = -0.30f + 0.025f * static_cast<float>(i); // 1,5 m por segundo
        Feet novo;
        ASSERT_NEAR(pes.plant(pernas, frente, 0.0f, lugar.so(), kDt).feet[0].ankle.y, novo.plant(pernas, frente, 0.0f, lugar.so(), kDt).feet[0].ankle.y, 1e-3f) << i;
    }
}

TEST(FeetTest, OElevadorNaoDeixaOPeParaTras)
{
    const Vec3 frente = { 0.0f, 0.0f, 1.0f };
    Feet       pes;
    for (int i = 0; i < 120; ++i)
    {
        const float             y = static_cast<float>(i) * 0.05f; // 3 m por segundo
        const std::vector<Aabb> chapa = { { { -2.0f, y - 0.2f, -2.0f }, { 2.0f, y, 2.0f } } };
        const auto              pernas = emPe({ 0.0f, y, 0.0f }, frente);
        const auto              pose = pes.plant(pernas, frente, y, chapa, kDt);
        ASSERT_LT(length(pose.feet[0].ankle - pernas[0].ankle), 1e-4f) << i;
        ASSERT_EQ(pose.drop, 0.0f) << i;
    }
}

TEST(FeetTest, NumDegrauOPeSobeDepressaMasNaoDeUmaVez)
{
    const std::vector<Aabb> lugar = { kPiso, { { -2.0f, 0.0f, 0.30f }, { 2.0f, 0.18f, 3.0f } } };
    const Vec3              frente = { 0.0f, 0.0f, 1.0f };
    Feet                    pes;
    float                   antes = kTornozelo, maior = 0.0f;
    for (int i = 0; i < 60; ++i)
    {
        auto pernas = emPe({}, frente);
        pernas[0].ankle.z = std::min(0.45f, 0.02f * static_cast<float>(i));
        const float y = pes.plant(pernas, frente, 0.0f, lugar, kDt).feet[0].ankle.y;
        maior = std::max(maior, std::fabs(y - antes));
        antes = y;
    }
    EXPECT_NEAR(antes, kTornozelo + 0.18f, 1e-3f); // chegou
    EXPECT_LT(maior, 0.10f);                       // em mais de um quadro
    EXPECT_GT(maior, 0.03f);                       // e sem demorar
}

TEST(FeetTest, BuracoEParedeNaoPuxamAPerna)
{
    const Vec3 frente = { 0.0f, 0.0f, 1.0f };
    // Na beirada de um abismo, com um pe para fora.
    const std::vector<Aabb> beirada = { { { -2.0f, -1.0f, -2.0f }, { 0.0f, 0.0f, 2.0f } } };
    auto                    pernas = emPe({}, frente);
    Feet                    pes;
    const auto              fora = pes.plant(pernas, frente, 0.0f, beirada, kDt);
    EXPECT_TRUE(fora.feet[0].ground);
    EXPECT_FALSE(fora.feet[1].ground);
    EXPECT_EQ(fora.drop, 0.0f);
    EXPECT_LT(length(fora.feet[1].ankle - pernas[1].ankle), 1e-5f);

    // De cara para uma parede: a ponta do pe nao sobe nela.
    const std::vector<Aabb> parede = { kPiso, { { -2.0f, 0.0f, 0.15f }, { 2.0f, 2.0f, 1.0f } } };
    pes.reset();
    EXPECT_LT(length(pes.plant(pernas, frente, 0.0f, parede, kDt).feet[0].ankle - pernas[0].ankle), 1e-5f);
}

TEST(FeetTest, NoArACorrecaoSomeAosPoucosEVolta)
{
    const Lugar l = rampa(20.0f);
    const Vec3  frente = { 1.0f, 0.0f, 0.0f };
    const auto  pernas = emPe({}, frente);
    Feet        pes;
    const auto  noChao = pes.plant(pernas, frente, 0.0f, l.so(), kDt);
    EXPECT_LT(noChao.drop, -0.02f);
    const auto logo = pes.plant(pernas, frente, 0.0f, l.so(), kDt, {}, false);
    EXPECT_LT(logo.drop, 0.5f * noChao.drop); // ainda nao largou
    EXPECT_GT(length(logo.feet[0].ankle - pernas[0].ankle), 0.5f * length(noChao.feet[0].ankle - pernas[0].ankle));
    EXPECT_LT(logo.feet[0].tilt.w, 1.0f);
    Feet::Pose fim;
    for (int i = 0; i < 180; ++i)
    {
        fim = pes.plant(pernas, frente, 0.0f, l.so(), kDt, {}, false);
    }
    EXPECT_EQ(fim.drop, 0.0f);
    EXPECT_EQ(fim.feet[0].tilt.w, 1.0f);
    EXPECT_LT(length(fim.feet[0].ankle - pernas[0].ankle), 1e-5f);
    for (int i = 0; i < 180; ++i)
    {
        fim = pes.plant(pernas, frente, 0.0f, l.so(), kDt);
    }
    EXPECT_NEAR(fim.drop, noChao.drop, 1e-3f);

    // Quem ja nasce no ar nao comeca corrigido.
    Feet novo;
    EXPECT_EQ(novo.plant(pernas, frente, 0.0f, l.so(), kDt, {}, false).drop, 0.0f);
}

TEST(FeetTest, OGiganteEOMesmoCorpoAumentado)
{
    constexpr float k = 1.7f;
    const Vec3      frente = { 0.0f, 0.0f, 1.0f };
    auto            pernas = emPe({}, frente);
    Feet            pequeno, grande;
    // So a ponta do pe alcanca o degrau: com as medidas do pequeno, o grande nao o acharia.
    const std::vector<Aabb> perto = { kPiso, { { -2.0f, 0.0f, 0.15f }, { 2.0f, 0.18f, 3.0f } } };
    const std::vector<Aabb> longe = { kPiso, { { -2.0f, 0.0f, 0.15f * k }, { 2.0f, 0.18f * k, 3.0f } } };
    const auto      a = pequeno.plant(pernas, frente, 0.0f, perto, kDt);
    for (Leg& p: pernas)
    {
        p = { p.hip * k, p.ankle * k, p.length * k };
    }
    const auto b = grande.plant(pernas, frente, 0.0f, longe, kDt, scaled({}, k));
    EXPECT_NEAR(a.feet[1].ankle.y, kTornozelo + 0.18f, 1e-4f);
    EXPECT_NEAR(b.drop, a.drop * k, 1e-4f);
    EXPECT_LT(length(b.feet[1].ankle - a.feet[1].ankle * k), 1e-4f);
}

TEST(FeetTest, QuemApareceNoutroLugarNaoTrazOAtraso)
{
    const Lugar             l = rampa(30.0f);
    const std::vector<Aabb> piso = { kPiso };
    const Vec3              frente = { 1.0f, 0.0f, 0.0f }; // de lado na rampa
    Feet                    usado, novo;
    (void)usado.plant(emPe({ 5.0f, 0.0f, 5.0f }, frente), frente, 0.0f, piso, kDt);
    usado.reset();
    const auto a = usado.plant(emPe({}, frente), frente, 0.0f, l.so(), kDt);
    const auto b = novo.plant(emPe({}, frente), frente, 0.0f, l.so(), kDt);
    EXPECT_EQ(a.drop, b.drop);
    EXPECT_EQ(a.feet[0].ankle.y, b.feet[0].ankle.y);
    EXPECT_LT(a.drop, -0.02f);
}

} // namespace
