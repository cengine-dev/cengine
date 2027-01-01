#include <gtest/gtest.h>

#include <cengine/collision3d/Walk.hpp>
#include <cengine/physics3d/World.hpp>

#include <cmath>
#include <cstring>
#include <vector>

using namespace cengine::physics3d;
using namespace cengine::math3d;
using cengine::collision3d::standing;
using cengine::collision3d::Terrain;

namespace {

constexpr float kDt = 1.0f / 60.0f;
const std::vector<Aabb> kChao = { { { -50, -1, -50 }, { 50, 0, 50 } } };
constexpr Shape         kCubo = Shape::box({ 0.5f, 0.5f, 0.5f });

void andar(World& w, const float segundos, const Solids& lugar)
{
    for (int i = 0; i < static_cast<int>(segundos * 60.0f + 0.5f); ++i)
    {
        w.step(kDt, lugar);
    }
}

/// Quanto o eixo Y dele saiu do prumo, em graus.
float inclinado(const Body& b) { return std::acos(std::min(1.0f, std::fabs(rotate(b.rotation, { 0, 1, 0 }).y))) * 57.2958f; }

} // namespace

TEST(WorldTest, ACaixaCaiPousaEDorme)
{
    World        w;
    const BodyId c = w.add({ .shape = kCubo, .position = { 0, 3, 0 } });
    andar(w, 0.5f, kChao);
    EXPECT_NEAR(w.body(c).position.y, 3.0f - 0.5f * 9.81f * 0.25f, 0.06f); // queda livre
    andar(w, 2.5f, kChao);
    EXPECT_NEAR(w.body(c).position.y, 0.5f, 0.005f);
    EXPECT_LT(inclinado(w.body(c)), 0.1f);
    EXPECT_TRUE(w.body(c).asleep);
    EXPECT_EQ(w.awake(), 0u);
}

TEST(WorldTest, APilhaDeDezFicaEmPe)
{
    World               w;
    std::vector<BodyId> pilha;
    for (int i = 0; i < 10; ++i)
    {
        pilha.push_back(w.add({ .shape = kCubo, .position = { 0, 0.5f + 1.01f * static_cast<float>(i), 0 } }));
    }
    andar(w, 10.0f, kChao);
    for (int i = 0; i < 10; ++i)
    {
        const Body& b = w.body(pilha[static_cast<std::size_t>(i)]);
        EXPECT_NEAR(b.position.y, 0.5f + static_cast<float>(i), 0.05f) << i;
        EXPECT_NEAR(b.position.x, 0.0f, 0.05f) << i;
        EXPECT_LT(inclinado(b), 0.5f) << i;
    }
    EXPECT_EQ(w.awake(), 0u);
}

TEST(WorldTest, APiramideFicaEmPeEDorme)
{
    World w;
    for (int fila = 0; fila < 8; ++fila)
    {
        for (int i = 0; i < 8 - fila; ++i)
        {
            w.add({ .shape = kCubo, .position = { static_cast<float>(i) * 1.05f + static_cast<float>(fila) * 0.525f, 0.5f + static_cast<float>(fila), 0 } });
        }
    }
    andar(w, 6.0f, kChao);
    EXPECT_EQ(w.awake(), 0u);
    float alto = 0.0f;
    for (const BodyId id: w.bodies())
    {
        alto = std::max(alto, w.body(id).position.y);
    }
    EXPECT_NEAR(alto, 7.5f, 0.05f);
}

TEST(WorldTest, QuemNasceForaDoPrumoTombaNumaFace)
{
    World        w;
    const BodyId c = w.add({ .shape = Shape::box({ 0.3f, 1.0f, 0.3f }), .position = { 0, 1.2f, 0 }, .rotation = fromAxisAngle({ 0, 0, 1 }, 0.5f) });
    andar(w, 5.0f, kChao);
    EXPECT_NEAR(w.body(c).position.y, 0.3f, 0.01f); // deitada
    EXPECT_NEAR(inclinado(w.body(c)), 90.0f, 1.0f);
}

// Com atrito 0,6 segura ate 31 graus.
TEST(WorldTest, OAtritoSeguraNaRampaEscorregaNaIngreme)
{
    for (const float graus: { 25.0f, 38.0f })
    {
        const Quat       q = fromAxisAngle({ 0, 0, 1 }, graus / 57.2958f);
        std::vector<Obb> rampa = { { { 0, 0, 0 }, { 30, 0.5f, 3 }, q } };
        World            w;
        const BodyId     c = w.add({ .shape = kCubo, .position = rotate(q, { 0, 1.0f, 0 }), .rotation = q });
        andar(w, 2.0f, Solids{ std::vector<Aabb>{}, rampa });
        const float andou = length(w.body(c).position - rotate(q, { 0, 1.0f, 0 }));
        if (graus < 31.0f)
        {
            EXPECT_LT(andou, 0.02f);
        }
        else
        {
            const float a = 9.81f * (std::sin(graus / 57.2958f) - 0.6f * std::cos(graus / 57.2958f));
            EXPECT_NEAR(andou, 0.5f * a * 4.0f, 0.3f);
        }
    }
}

TEST(WorldTest, ABolaRolaNaRampaEParaNoChao)
{
    const Quat       q = fromAxisAngle({ 0, 0, 1 }, -0.3f);
    std::vector<Obb> rampa = { { { -5, 0, 0 }, { 4, 0.5f, 3 }, q } };
    World            w;
    const BodyId     c = w.add({ .shape = Shape::ball(0.3f), .position = { -7, 2.0f, 0 } });
    andar(w, 2.0f, Solids{ kChao, rampa });
    EXPECT_GT(w.body(c).velocity.x, 1.0f);
    EXPECT_NEAR(w.body(c).spin.z * -0.3f, w.body(c).velocity.x, 0.3f); // rola, e nao desliza
    andar(w, 30.0f, Solids{ kChao, rampa });
    EXPECT_TRUE(w.body(c).asleep);
    EXPECT_NEAR(w.body(c).position.y, 0.3f, 0.01f);
}

TEST(WorldTest, OBarrilDeitadoRolaEmPeFica)
{
    World        w;
    const BodyId deitado = w.add({ .shape = Shape::capsule(1.2f, 0.3f), .position = { 0, 0.3f, 0 }, .rotation = fromAxisAngle({ 0, 0, 1 }, 1.5708f), .velocity = { 0, 0, 3 } });
    andar(w, 1.0f, kChao);
    EXPECT_GT(w.body(deitado).position.z, 1.0f);
    EXPECT_NEAR(w.body(deitado).position.y, 0.3f, 0.01f);
}

TEST(WorldTest, OQueQuicaVoltaEOQueNaoQuicaFica)
{
    World        w;
    const BodyId bola = w.add({ .shape = Shape::ball(0.2f), .position = { 0, 2.2f, 0 }, .bounce = 0.8f });
    const BodyId pedra = w.add({ .shape = Shape::ball(0.2f), .position = { 3, 2.2f, 0 } });
    float        altoDaBola = 0.0f, altoDaPedra = 0.0f;
    for (int i = 0; i < 100; ++i)
    {
        w.step(kDt, kChao);
        if (i > 45)
        {
            altoDaBola = std::max(altoDaBola, w.body(bola).position.y);
            altoDaPedra = std::max(altoDaPedra, w.body(pedra).position.y);
        }
    }
    EXPECT_NEAR(altoDaBola, 0.2f + 2.0f * 0.64f, 0.15f);
    EXPECT_LT(altoDaPedra, 0.21f);
}

// Um piso de ladrilhos: a emenda nao segura nem faz pular quem desliza, no chao ou caindo rente a um muro de blocos.
TEST(WorldTest, AEmendaDoPisoNaoSegura)
{
    std::vector<Aabb> ladrilhos;
    for (int i = -3; i < 30; ++i)
    {
        ladrilhos.push_back({ { static_cast<float>(i), -0.5f, -2 }, { static_cast<float>(i + 1), 0, 2 } });
    }
    World        w;
    World        liso;
    const BodyDesc d = { .shape = Shape::box({ 0.4f, 0.4f, 0.4f }), .position = { 0, 0.4f, 0 }, .velocity = { 8, 0, 0 }, .friction = 0.15f };
    const BodyId a = w.add(d);
    const BodyId b = liso.add(d);
    float        alto = 0.0f;
    for (int i = 0; i < 240; ++i)
    {
        w.step(kDt, ladrilhos);
        liso.step(kDt, kChao);
        alto = std::max(alto, w.body(a).position.y);
    }
    EXPECT_LT(alto, 0.405f);
    EXPECT_GT(w.body(a).position.x, 8.0f);
    EXPECT_NEAR(w.body(a).position.x, liso.body(b).position.x, 0.3f);

    std::vector<Aabb> muro;
    for (int i = 0; i < 20; ++i)
    {
        muro.push_back({ { -1, static_cast<float>(i), -2 }, { 0, static_cast<float>(i + 1), 2 } });
    }
    World        m;
    const BodyId c = m.add({ .shape = Shape::box({ 0.4f, 0.4f, 0.4f }), .position = { 0.4f, 18, 0 }, .velocity = { -1, 0, 0 }, .friction = 0.0f });
    andar(m, 1.0f, muro);
    EXPECT_LT(m.body(c).position.y, 18.0f - 4.0f);
}

TEST(WorldTest, NemAMaisRapidaAtravessaAParedeFina)
{
    const std::vector<Aabb> lugar = { { { -50, -1, -50 }, { 50, 0, 50 } }, { { 5, 0, -5 }, { 5.1f, 5, 5 } } };
    for (const float v: { 10.0f, 30.0f, 60.0f, 95.0f })
    {
        for (const Shape& s: { Shape::ball(0.1f), Shape::box({ 0.1f, 0.1f, 0.1f }), Shape::capsule(0.4f, 0.1f) })
        {
            World        w;
            const BodyId c = w.add({ .shape = s, .position = { 0, 1.5f, 0 }, .velocity = { v, 0, 0 }, .spin = { 3, 5, 2 } });
            andar(w, 2.0f, lugar);
            EXPECT_LT(w.body(c).position.x, 5.0f) << v << " raio " << s.radius;
            EXPECT_GT(w.body(c).position.y, 0.05f);
        }
    }
}

TEST(WorldTest, UmaRapidaContraOutraNaoAtravessa)
{
    World        w({ .gravity = {} });
    const BodyId alvo = w.add({ .shape = Shape::box({ 0.05f, 1, 1 }), .position = { 5, 0, 0 }, .damping = 0.0f });
    const BodyId bala = w.add({ .shape = Shape::ball(0.1f), .position = { 0, 0, 0 }, .velocity = { 90, 0, 0 }, .damping = 0.0f });
    andar(w, 1.0f, {});
    EXPECT_LT(w.body(bala).position.x, w.body(alvo).position.x);
    EXPECT_GT(w.body(alvo).velocity.x, 5.0f);
    EXPECT_NEAR(w.body(alvo).velocity.x * 10.0f + w.body(bala).velocity.x * 10.0f, 900.0f, 0.5f); // o impulso se conserva
}

TEST(WorldTest, ABatidaViraUmHitUmaVezSo)
{
    World        w;
    const BodyId c = w.add({ .shape = kCubo, .position = { 0, 2.5f, 0 } });
    int          batidas = 0;
    for (int i = 0; i < 180; ++i)
    {
        w.step(kDt, kChao);
        for (const Hit& h: w.hits())
        {
            ++batidas;
            EXPECT_EQ(h.body, c);
            EXPECT_FALSE(h.other);
            EXPECT_NEAR(h.speed, std::sqrt(2.0f * 9.81f * 2.0f), 0.4f);
            EXPECT_NEAR(h.normal.y, 1.0f, 1e-3f);
        }
    }
    EXPECT_EQ(batidas, 1);
}

TEST(WorldTest, QuemAndaEmpurraALeveENaoAPesada)
{
    for (const auto& [massa, anda]: { std::pair{ 20.0f, true }, std::pair{ 300.0f, false } })
    {
        World        w;
        const BodyId c = w.add({ .shape = kCubo, .position = { 2, 0.5f, 0 }, .mass = massa });
        andar(w, 1.0f, kChao);
        Vec3 pes = { 0, 0, 0 };
        for (int i = 0; i < 120; ++i)
        {
            const Capsule eu = standing(pes, 1.8f, 0.35f);
            w.push(eu, { 3, 0, 0 }, 400.0f);
            w.step(kDt, kChao);
            std::vector<Obb> caixas;
            w.collectBoxes(caixas);
            pes = pes + walk(eu, { 3, -1, 0 }, kDt, Solids{ kChao, caixas }, 0.3f).displacement;
        }
        EXPECT_LT(pes.x + 0.35f, w.body(c).position.x - 0.45f) << massa; // ninguem entrou em ninguem
        if (anda)
        {
            EXPECT_GT(w.body(c).position.x, 5.0f);
            EXPECT_GT(pes.x, 4.0f);
        }
        else
        {
            EXPECT_NEAR(w.body(c).position.x, 2.0f, 0.02f);
        }
    }
}

TEST(WorldTest, AExplosaoJogaParaForaEMaisQuemEstaPerto)
{
    World        w;
    const BodyId perto = w.add({ .shape = kCubo, .position = { 1.5f, 0.5f, 0 } });
    const BodyId longe = w.add({ .shape = kCubo, .position = { -3, 0.5f, 0 } });
    const BodyId fora = w.add({ .shape = kCubo, .position = { 0, 0.5f, 20 } });
    andar(w, 1.0f, kChao);
    w.blast({ 0, 0.2f, 0 }, 5.0f, 80.0f);
    w.step(kDt, kChao);
    EXPECT_GT(w.body(perto).velocity.x, 2.0f);
    EXPECT_LT(w.body(longe).velocity.x, -0.5f);
    EXPECT_GT(w.body(perto).velocity.x, -w.body(longe).velocity.x);
    EXPECT_TRUE(w.body(fora).asleep);
}

// Sobe, para, desce, e leva para o lado. A caixa vai em cima, sem afundar nem escorregar.
TEST(WorldTest, OElevadorLevaACaixa)
{
    std::vector<Aabb> lugar = { { { -1, -0.2f, -1 }, { 1, 0, 1 } } };
    World             w;
    const BodyId      c = w.add({ .shape = Shape::box({ 0.3f, 0.3f, 0.3f }), .position = { 0, 0.3f, 0 } });
    andar(w, 1.0f, lugar);
    ASSERT_TRUE(w.body(c).asleep);
    Vec3 agora = {};
    for (const Vec3& v: { Vec3{ 0, 2, 0 }, Vec3{ 0, 0, 0 }, Vec3{ 1.5f, 0, 0 }, Vec3{ 0, -2, 0 } })
    {
        for (int i = 0; i < 90; ++i)
        {
            agora = agora + (v - agora) * 0.05f; // ganha velocidade aos poucos: parando de uma vez, ela pularia
            const Mover m[] = { { .box = 0, .by = agora * kDt } };
            w.step(kDt, lugar, m);
            lugar[0] = { lugar[0].min + m[0].by, lugar[0].max + m[0].by };
            EXPECT_NEAR(w.body(c).position.y - lugar[0].max.y, 0.3f, 0.03f) << i << " v " << v.x << "," << v.y;
        }
        EXPECT_NEAR(w.body(c).position.x - lugar[0].min.x, 1.0f, 0.2f) << v.x << "," << v.y;
    }
}

// Um teto que desce ate meio metro do chao, e os corpos sao mais altos que isso: o corpo entra no teto, ou sai pelo lado, e nunca no chao.
TEST(WorldTest, OEsmagadoNaoAtravessaOChao)
{
    for (const Shape& s: { Shape::ball(0.35f), Shape::box({ 0.4f, 0.4f, 0.4f }), Shape::capsule(1.0f, 0.3f) })
    {
        std::vector<Aabb> lugar = { kChao[0], { { -2, 2, -2 }, { 2, 2.3f, 2 } } };
        World             w;
        const BodyId      c = w.add({ .shape = s, .position = { 0.1f, 0.6f, 0 } });
        for (int i = 0; i < 180; ++i)
        {
            const Mover m[] = { { .box = 1, .by = { 0, i < 90 ? -1.0f * kDt : 0.0f, 0 } } };
            w.step(kDt, lugar, m);
            lugar[1] = { lugar[1].min + m[0].by, lugar[1].max + m[0].by };
            ASSERT_GT(w.body(c).position.y, 0.05f) << i << " raio " << s.radius;
        }
    }
}

TEST(WorldTest, NoTerrenoACaixaPousaEABolaDesceOMorro)
{
    std::vector<float> alturas(41 * 41);
    for (int j = 0; j < 41; ++j)
    {
        for (int i = 0; i < 41; ++i)
        {
            alturas[static_cast<std::size_t>(j * 41 + i)] = 0.2f * static_cast<float>(i);
        }
    }
    const Terrain     t{ .heights = alturas, .columns = 41, .rows = 41, .cell = 1.0f, .origin = { -20, 0, -20 } };
    const Solids      lugar{ std::vector<Aabb>{}, {}, t };
    World             w;
    const BodyId      caixa = w.add({ .shape = kCubo, .position = { 0, 6, 0 } });
    const BodyId      bola = w.add({ .shape = Shape::ball(0.3f), .position = { 0, 5, 5 } });
    andar(w, 3.0f, lugar);
    EXPECT_TRUE(w.body(caixa).asleep);
    EXPECT_NEAR(w.body(caixa).position.y, 4.0f + 0.2f * w.body(caixa).position.x + 0.5f / std::cos(std::atan(0.2f)), 0.02f);
    EXPECT_LT(w.body(bola).position.x, -3.0f);
    EXPECT_NEAR(w.body(bola).position.y, 4.0f + 0.2f * w.body(bola).position.x + 0.3f / std::cos(std::atan(0.2f)), 0.03f);
}

TEST(WorldTest, TirarADeBaixoAcordaAsDeCima)
{
    World        w;
    const BodyId baixo = w.add({ .shape = kCubo, .position = { 0, 0.5f, 0 } });
    const BodyId cima = w.add({ .shape = kCubo, .position = { 0, 1.5f, 0 } });
    andar(w, 2.0f, kChao);
    ASSERT_EQ(w.awake(), 0u);
    w.remove(baixo);
    EXPECT_FALSE(w.has(baixo));
    EXPECT_EQ(w.size(), 1u);
    andar(w, 2.0f, kChao);
    EXPECT_NEAR(w.body(cima).position.y, 0.5f, 0.01f);

    const BodyId novo = w.add({ .shape = kCubo, .position = { 5, 0.5f, 0 } });
    EXPECT_EQ(novo.index, baixo.index); // a vaga volta, e o numero velho nao
    EXPECT_FALSE(w.has(baixo));
    EXPECT_TRUE(w.has(novo));
}

TEST(WorldTest, OBlocoQueSomeSoAcordaQuemSeAvisa)
{
    std::vector<Aabb> lugar = { kChao[0], { { -1, 0, -1 }, { 1, 2, 1 } } };
    World             w;
    const BodyId      c = w.add({ .shape = kCubo, .position = { 0, 2.5f, 0 } });
    andar(w, 2.0f, lugar);
    w.wake(lugar[1]);
    lugar.pop_back();
    andar(w, 2.0f, lugar);
    EXPECT_NEAR(w.body(c).position.y, 0.5f, 0.01f);
}

TEST(WorldTest, ORaioAchaOCorpoMaisPerto)
{
    World        w;
    const BodyId perto = w.add({ .shape = kCubo, .position = { 3, 0.5f, 0 } });
    w.add({ .shape = kCubo, .position = { 6, 0.5f, 0 } });
    const auto h = w.raycast({ { 0, 0.5f, 0 }, { 1, 0, 0 } });
    ASSERT_TRUE(h);
    EXPECT_EQ(h->body, perto);
    EXPECT_NEAR(h->hit.distance, 2.5f, 1e-4f);
    EXPECT_FALSE(w.raycast({ { 0, 0.5f, 0 }, { -1, 0, 0 } }));
}

// Trezentos corpos caem num monte: ninguem atravessa o chao, ninguem dispara, todos param, e a segunda vez e igual bit a
// bit. Com o indice do lugar tambem.
TEST(WorldTest, OMonteParaEARepeticaoEIgual)
{
    std::vector<Aabb> lugar = kChao;
    for (const float s: { -1.0f, 1.0f })
    {
        lugar.push_back({ { s * 4 - 0.25f, 0, -4 }, { s * 4 + 0.25f, 3, 4 } });
        lugar.push_back({ { -4, 0, s * 4 - 0.25f }, { 4, 3, s * 4 + 0.25f } });
    }
    const cengine::collision3d::Index indice{ Solids{ lugar } };
    std::vector<Body>                 primeira;
    for (int vez = 0; vez < 3; ++vez)
    {
        World w;
        for (int i = 0; i < 300; ++i)
        {
            const float x = static_cast<float>(i % 6) - 2.5f, z = static_cast<float>(i / 6 % 6) - 2.5f, y = 1.0f + static_cast<float>(i / 36) * 0.9f;
            const Shape s = i % 3 == 0 ? Shape::ball(0.25f) : i % 3 == 1 ? Shape::box({ 0.3f, 0.2f, 0.35f }) : Shape::capsule(0.9f, 0.2f);
            w.add({ .shape = s, .position = { x + 0.01f * static_cast<float>(i % 7), y, z }, .rotation = fromAxisAngle({ 1, 0, 1 }, static_cast<float>(i)) });
        }
        float rapido = 0.0f;
        for (int i = 0; i < 60 * 12; ++i)
        {
            w.step(kDt, vez == 2 ? Solids{ lugar, {}, {}, &indice } : Solids{ lugar });
            for (const BodyId id: w.bodies())
            {
                rapido = std::max(rapido, length(w.body(id).velocity));
            }
        }
        EXPECT_LT(rapido, 16.0f);
        std::vector<Body> agora;
        for (const BodyId id: w.bodies())
        {
            agora.push_back(w.body(id));
            EXPECT_GT(w.body(id).position.y, 0.15f);
            EXPECT_LT(std::fabs(w.body(id).position.x), 12.0f);
        }
        if (vez == 0)
        {
            primeira = agora;
            andar(w, 15.0f, lugar); // um preso entre outros pode demorar
            EXPECT_EQ(w.awake(), 0u);
        }
        for (std::size_t i = 0; i < agora.size(); ++i)
        {
            ASSERT_EQ(std::memcmp(&agora[i].position, &primeira[i].position, sizeof(Vec3)), 0) << "vez " << vez << " corpo " << i;
        }
    }
}
