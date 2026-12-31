#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <random>

#include <cengine/math3d/Limb.hpp>

// A perna que alcanca um ponto (task 67). Os testes aplicam os giros nos ossos, como quem desenha faz: o que
// vale e onde a ponta chega assim, e nao o que a conta diz de si.

namespace {

using namespace cengine::math3d;

struct Sorte
{
    std::mt19937 motor{ 67 };
    float        entre(const float a, const float b) { return std::uniform_real_distribution<float>(a, b)(motor); }
    Vec3         ponto(const float ate) { return { entre(-ate, ate), entre(-ate, ate), entre(-ate, ate) }; }
    Vec3         direcao()
    {
        Vec3 v;
        do
        {
            v = ponto(1.0f);
        } while (length(v) < 0.1f || length(v) > 1.0f);
        return normalized(v);
    }
};

struct Perna
{
    Vec3 quadril, joelho, pe;
};

Perna dobrada(const Perna& p, const LimbBend& b)
{
    const Vec3 joelho = p.quadril + rotate(b.upper, p.joelho - p.quadril);
    return { p.quadril, joelho, joelho + rotate(b.lower, rotate(b.upper, p.pe - p.joelho)) };
}

Perna qualquer(Sorte& s)
{
    const Vec3 quadril = s.ponto(3.0f);
    const Vec3 joelho = quadril + s.direcao() * s.entre(0.2f, 0.7f);
    return { quadril, joelho, joelho + s.direcao() * s.entre(0.2f, 0.7f) };
}

float giro(const Quat& q) { return 2.0f * std::atan2(length({ q.x, q.y, q.z }), std::fabs(q.w)); }

constexpr Vec3  kFrente = { 0.0f, 0.0f, 1.0f };
constexpr Perna kEmPe = { { 0.1f, 0.80f, 0.0f }, { 0.1f, 0.44f, 0.0f }, { 0.1f, 0.08f, 0.0f } }; // a do boneco

TEST(LimbTest, OPeChegaAoAlvoSemMudarOsOssos)
{
    Sorte s;
    for (int i = 0; i < 20000; ++i)
    {
        const Perna p = qualquer(s);
        const float a = length(p.joelho - p.quadril), b = length(p.pe - p.joelho);
        const Vec3  alvo = p.quadril + s.direcao() * s.entre(std::fabs(a - b) + 1e-3f, a + b - 1e-3f);
        const auto  r = bend(p.quadril, p.joelho, p.pe, alvo, s.direcao());
        const Perna d = dobrada(p, r);
        ASSERT_TRUE(r.reached) << i;
        ASSERT_LT(length(d.pe - alvo), 1e-3f) << i;
        ASSERT_NEAR(length(d.joelho - d.quadril), a, 1e-4f) << i;
        ASSERT_NEAR(length(d.pe - d.joelho), b, 1e-4f) << i;
        ASSERT_LT(length(d.joelho - r.mid) + length(d.pe - r.end), 1e-3f) << i; // o que ela diz de si
    }
}

TEST(LimbTest, OJoelhoApontaParaOLadoPedido)
{
    Sorte s;
    for (int i = 0; i < 20000; ++i)
    {
        const Perna p = qualquer(s);
        const float a = length(p.joelho - p.quadril), b = length(p.pe - p.joelho);
        const Vec3  alvo = p.quadril + s.direcao() * s.entre(std::fabs(a - b) + 0.05f, a + b - 0.05f);
        const Vec3  lado = s.direcao();
        const Vec3  eixo = normalized(alvo - p.quadril);
        const Vec3  pedido = lado - eixo * dot(lado, eixo);
        if (length(pedido) < 0.1f)
        {
            continue;
        }
        const Vec3 joelho = dobrada(p, bend(p.quadril, p.joelho, p.pe, alvo, lado * s.entre(0.1f, 9.0f))).joelho - p.quadril;
        const Vec3 fora = joelho - eixo * dot(joelho, eixo);
        ASSERT_GT(dot(normalized(fora), normalized(pedido)), 0.999f) << i;
    }
}

TEST(LimbTest, LongeDemaisElaEsticaNaDirecaoEPara)
{
    Sorte s;
    for (int i = 0; i < 5000; ++i)
    {
        const Perna p = qualquer(s);
        const float toda = length(p.joelho - p.quadril) + length(p.pe - p.joelho);
        const Vec3  para = s.direcao();
        const auto  r = bend(p.quadril, p.joelho, p.pe, p.quadril + para * (toda * s.entre(1.01f, 20.0f)), s.direcao());
        ASSERT_FALSE(r.reached) << i;
        ASSERT_LT(length(dobrada(p, r).pe - (p.quadril + para * toda)), 1e-3f) << i;
    }
}

TEST(LimbTest, PertoDemaisElaDobraAteOLimite)
{
    const Perna curta = { {}, { 0.0f, -0.6f, 0.0f }, { 0.0f, -0.9f, 0.0f } }; // 0,6 e 0,3: a menos de 0,3 nao chega
    const auto  r = bend(curta.quadril, curta.joelho, curta.pe, { 0.0f, -0.1f, 0.0f }, kFrente);
    EXPECT_FALSE(r.reached);
    EXPECT_LT(length(dobrada(curta, r).pe - Vec3{ 0.0f, -0.3f, 0.0f }), 1e-4f);
}

TEST(LimbTest, QuemJaEstaLaNaoSeMexe)
{
    // Com o joelho ja para a frente, como em todo o andar do boneco. No plano a correcao nao pode mudar a pose.
    Sorte s;
    for (int i = 0; i < 5000; ++i)
    {
        const float coxa = s.entre(-1.0f, 1.0f), canela = coxa - s.entre(0.02f, 1.5f); // do prumo para a frente
        if (coxa + canela < -2.6f)
        {
            continue; // o pe passou da altura do quadril, por tras: ali a frente ja e o outro lado
        }
        const Vec3  joelho = Vec3{ 0.0f, -std::cos(coxa), std::sin(coxa) } * 0.36f;
        const Vec3  pe = joelho + Vec3{ 0.0f, -std::cos(canela), std::sin(canela) } * 0.36f;
        const auto  r = bend({}, joelho, pe, pe, kFrente);
        ASSERT_TRUE(r.reached) << i;
        ASSERT_LT(giro(r.upper) + giro(r.lower), 4e-3f) << i; // um quarto de grau
    }
    // Esticada, tambem.
    const auto r = bend(kEmPe.quadril, kEmPe.joelho, kEmPe.pe, kEmPe.pe, kFrente);
    EXPECT_TRUE(r.reached);
    EXPECT_LT(length(dobrada(kEmPe, r).joelho - kEmPe.joelho), 1e-3f);
}

TEST(LimbTest, UmAlvoQueAndaPoucoMovePouco)
{
    // Um caminho por toda a volta do quadril, longe de esticar. Um lado que trocasse no meio daria um tranco.
    Vec3 antes{};
    for (int i = 0; i <= 4000; ++i)
    {
        const float t = 6.283185f * static_cast<float>(i) / 4000.0f;
        const Vec3  alvo = kEmPe.quadril + Vec3{ 0.25f * std::cos(t), -0.45f + 0.12f * std::sin(3.0f * t), 0.25f * std::sin(t) };
        const Vec3  joelho = dobrada(kEmPe, bend(kEmPe.quadril, kEmPe.joelho, kEmPe.pe, alvo, kFrente)).joelho;
        if (i > 0)
        {
            ASSERT_LT(length(joelho - antes), 4e-3f) << i;
        }
        antes = joelho;
    }
}

TEST(LimbTest, OGiroNaoTorceAPerna)
{
    // Tudo no plano da perna: os giros sao em volta do eixo que atravessa o joelho, e a caixa da coxa nao rola.
    const auto r = bend(kEmPe.quadril, kEmPe.joelho, kEmPe.pe, { 0.1f, 0.40f, 0.2f }, kFrente);
    EXPECT_TRUE(r.reached);
    for (const Quat& q: { r.upper, r.lower })
    {
        EXPECT_GT(giro(q), 0.1f);
        EXPECT_NEAR(q.y, 0.0f, 1e-5f);
        EXPECT_NEAR(q.z, 0.0f, 1e-5f);
    }
}

TEST(LimbTest, OQueNaoTemRespostaNaoViraNaN)
{
    const auto inteiro = [](const LimbBend& b) {
        return std::isfinite(b.upper.x + b.upper.w + b.lower.x + b.lower.w + b.mid.x + b.mid.y + b.mid.z + b.end.x + b.end.y + b.end.z);
    };
    const auto& [q, j, p] = kEmPe;
    EXPECT_TRUE(inteiro(bend(q, j, p, q, kFrente)));                       // em cima da raiz
    EXPECT_TRUE(inteiro(bend(q, j, p, { 0.1f, 0.3f, 0.0f }, {})));         // sem lado, esticada
    EXPECT_TRUE(inteiro(bend(q, j, p, { 0.1f, 0.3f, 0.0f }, { 0, -1, 0 }))); // o lado e o do proprio alvo
    EXPECT_LT(length(dobrada(kEmPe, bend(q, j, p, { 0.1f, 1.4f, 0.0f }, kFrente)).pe - Vec3{ 0.1f, 1.4f, 0.0f }), 1e-3f); // para cima
    // Do prumo para baixo ao prumo para cima: meia-volta exata, que nao tem eixo proprio.
    constexpr Perna redonda = { {}, { 0.0f, -0.5f, 0.0f }, { 0.0f, -1.0f, 0.0f } };
    EXPECT_LT(length(dobrada(redonda, bend({}, redonda.joelho, redonda.pe, { 0.0f, 1.0f, 0.0f }, kFrente)).pe - Vec3{ 0.0f, 1.0f, 0.0f }), 1e-3f);
    const auto semOsso = bend(q, q, p, { 0.1f, 0.3f, 0.0f }, kFrente);
    EXPECT_TRUE(inteiro(semOsso));
    EXPECT_FALSE(semOsso.reached);
    EXPECT_EQ(giro(semOsso.upper) + giro(semOsso.lower), 0.0f);
}

} // namespace
