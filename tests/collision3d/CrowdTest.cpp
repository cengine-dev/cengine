// Muita gente no mesmo lugar (task 72).

#include <cengine/collision3d/Crowd.hpp>
#include <cengine/collision3d/Walk.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace cengine::collision3d;

namespace {

constexpr float kDt = 1.0f / 60.0f;

const std::vector<Aabb> kChao = { { { -20.0f, -1.0f, -20.0f }, { 20.0f, 0.0f, 20.0f } } };

float noPlano(const Vec3& a, const Vec3& b) { return std::hypot(a.x - b.x, a.z - b.z); }

/// O par mais junto: quanto falta para ele nao se encostar.
float piorEncontro(const std::vector<Crowded>& todos)
{
    float pior = 0.0f;
    for (std::size_t i = 0; i < todos.size(); ++i)
    {
        for (std::size_t j = 0; j < i; ++j)
        {
            pior = std::max(pior, todos[i].radius + todos[j].radius - noPlano(todos[i].feet, todos[j].feet));
        }
    }
    return pior;
}

void repetir(std::vector<Crowded>& todos, const Solids& solidos, const int vezes)
{
    for (int i = 0; i < vezes; ++i)
    {
        separate(todos, solidos);
    }
}

/// Anda com todos na direcao do `going`, a 3 m/s, e afasta.
void passo(std::vector<Crowded>& todos, const Solids& solidos)
{
    for (Crowded& c: todos)
    {
        c.feet = c.feet + walk(standing(c.feet, c.height, c.radius), c.going * 3.0f, kDt, solidos, c.stepHeight).displacement;
    }
    separate(todos, solidos);
}

} // namespace

TEST(CrowdTest, DoisEncostadosSeAfastamPorIgual)
{
    std::vector<Crowded> dois = { { .feet = { -0.1f, 0.0f, 0.0f } }, { .feet = { 0.1f, 0.0f, 0.0f } } };
    repetir(dois, { kChao }, 20);
    EXPECT_NEAR(dois[1].feet.x - dois[0].feet.x, 0.8f, 1e-3f);
    EXPECT_NEAR(dois[0].feet.x + dois[1].feet.x, 0.0f, 1e-3f);
    EXPECT_NEAR(dois[0].feet.y, 0.0f, 1e-3f);
}

TEST(CrowdTest, QuemNaoSeTocaNaoSaiDoLugar)
{
    std::vector<Crowded> longe = { { .feet = { 0.0f, 0.0f, 0.0f } }, { .feet = { 0.81f, 0.0f, 0.0f } }, { .feet = { 0.0f, 0.0f, 5.0f } } };
    const auto           antes = longe;
    separate(longe, { kChao });
    for (std::size_t i = 0; i < longe.size(); ++i)
    {
        EXPECT_EQ(longe[i].feet.x, antes[i].feet.x);
        EXPECT_EQ(longe[i].feet.z, antes[i].feet.z);
    }
}

TEST(CrowdTest, QuemNaoCedeFicaEOOutroSaiTudo)
{
    std::vector<Crowded> dois = { { .feet = { 0.0f, 0.0f, 0.0f }, .gives = 0.0f }, { .feet = { 0.3f, 0.0f, 0.0f } } };
    repetir(dois, { kChao }, 20);
    EXPECT_EQ(dois[0].feet.x, 0.0f);
    EXPECT_NEAR(dois[1].feet.x, 0.8f, 1e-3f);

    std::vector<Crowded> pedras = { { .gives = 0.0f }, { .feet = { 0.3f, 0.0f, 0.0f }, .gives = 0.0f } };
    separate(pedras, { kChao });
    EXPECT_EQ(pedras[1].feet.x, 0.3f);
}

TEST(CrowdTest, EmAndaresDiferentesNaoSeEmpurram)
{
    const std::vector<Aabb> andares = { kChao[0], { { -5.0f, 2.0f, -5.0f }, { 5.0f, 2.2f, 5.0f } } };
    std::vector<Crowded>    dois = { { .feet = { 0.0f, 0.0f, 0.0f } }, { .feet = { 0.1f, 2.2f, 0.0f } } };
    separate(dois, { andares });
    EXPECT_EQ(dois[0].feet.x, 0.0f);
    EXPECT_EQ(dois[1].feet.x, 0.1f);
}

TEST(CrowdTest, NinguemAtravessaAParede)
{
    const std::vector<Aabb> lugar = { kChao[0], { { -1.0f, 0.0f, -5.0f }, { -0.5f, 3.0f, 5.0f } } };
    std::vector<Crowded>    dois = { { .feet = { -0.1f, 0.0f, 0.0f } }, { .feet = { 0.1f, 0.0f, 0.0f } } };
    repetir(dois, { lugar }, 60);
    EXPECT_GE(dois[0].feet.x, -0.1f - 2e-3f); // ja estava encostado nela
    EXPECT_NEAR(dois[1].feet.x - dois[0].feet.x, 0.8f, 2e-3f); // o outro e que sai, aos poucos
}

TEST(CrowdTest, NinguemEJogadoDaBeirada)
{
    const std::vector<Aabb> mesa = { { { -3.0f, 1.0f, -3.0f }, { 0.0f, 2.0f, 3.0f } } };
    std::vector<Crowded>    todos;
    for (int i = 0; i < 12; ++i)
    {
        todos.push_back({ .feet = { -0.05f - 0.1f * static_cast<float>(i % 3), 2.0f, 0.1f * static_cast<float>(i) } });
    }
    repetir(todos, { mesa }, 200);
    for (const Crowded& c: todos)
    {
        EXPECT_LE(c.feet.x, 1e-3f);
        EXPECT_NEAR(c.feet.y, 2.0f, 1e-2f);
    }
}

TEST(CrowdTest, QuemEstaNoArPodeSerEmpurrado)
{
    std::vector<Crowded> dois = { { .feet = { 0.0f, 5.0f, 0.0f } }, { .feet = { 0.2f, 5.0f, 0.0f } } };
    repetir(dois, { kChao }, 20);
    EXPECT_NEAR(dois[1].feet.x - dois[0].feet.x, 0.8f, 1e-2f);
}

TEST(CrowdTest, UmMonteNoMesmoPontoSeEspalhaParaTodosOsLados)
{
    std::vector<Crowded> monte(20);
    repetir(monte, { kChao }, 600);
    EXPECT_LT(piorEncontro(monte), 0.02f);
    const auto [minX, maxX] = std::ranges::minmax(monte, {}, [](const Crowded& c) { return c.feet.x; });
    const auto [minZ, maxZ] = std::ranges::minmax(monte, {}, [](const Crowded& c) { return c.feet.z; });
    EXPECT_GT(maxX.feet.x - minX.feet.x, 2.0f);
    EXPECT_GT(maxZ.feet.z - minZ.feet.z, 2.0f);
}

TEST(CrowdTest, DoisDeFrenteNaMesmaLinhaContornam)
{
    std::vector<Crowded> dois = { { .feet = { -2.0f, 0.0f, 0.0f }, .going = { 1.0f, 0.0f, 0.0f } }, { .feet = { 2.0f, 0.0f, 0.0f }, .going = { -1.0f, 0.0f, 0.0f } } };
    for (int i = 0; i < 60 * 3; ++i)
    {
        passo(dois, { kChao });
    }
    EXPECT_GT(dois[0].feet.x, 2.0f);
    EXPECT_LT(dois[1].feet.x, -2.0f);
}

TEST(CrowdTest, DezContraDezPassamPeloCorredor)
{
    // 2,4 m de largura: cabem tres lado a lado, sem folga.
    const std::vector<Aabb> corredor = { kChao[0], { { -8.0f, 0.0f, 1.2f }, { 8.0f, 3.0f, 2.0f } }, { { -8.0f, 0.0f, -2.0f }, { 8.0f, 3.0f, -1.2f } } };
    std::vector<Crowded>    todos;
    for (int i = 0; i < 20; ++i)
    {
        const float lado = i < 10 ? -1.0f : 1.0f;
        todos.push_back({ .feet = { lado * (3.0f + 0.9f * static_cast<float>(i % 10)), 0.0f, 0.3f * static_cast<float>(i % 3 - 1) }, .going = { -lado, 0.0f, 0.0f } });
    }
    const auto passou = [&] {
        return std::ranges::all_of(todos, [](const Crowded& c) { return c.feet.x * c.going.x > 3.0f; });
    };
    int quadros = 0;
    for (; quadros < 60 * 30 && !passou(); ++quadros)
    {
        passo(todos, { corredor });
        for (Crowded& c: todos)
        {
            c.going = c.feet.x * c.going.x > 12.0f ? Vec3{} : c.going; // longe da saida, para
        }
    }
    EXPECT_TRUE(passou());
    EXPECT_LT(quadros, 60 * 15); // livres, sao 5 segundos
    for (const Crowded& c: todos)
    {
        EXPECT_LT(std::fabs(c.feet.z), std::fabs(c.feet.x) < 8.0f ? 0.81f : 20.0f);
    }
}

TEST(CrowdTest, AOrdemDaListaNaoMudaOResultado)
{
    std::vector<Crowded> ida;
    for (int i = 0; i < 15; ++i)
    {
        ida.push_back({ .feet = { 0.37f * static_cast<float>(i), 0.0f, 0.21f * static_cast<float>(i * i % 5) }, .radius = 0.3f + 0.02f * static_cast<float>(i) });
    }
    std::vector<Crowded> volta(ida.rbegin(), ida.rend());
    repetir(ida, { kChao }, 10);
    repetir(volta, { kChao }, 10);
    for (std::size_t i = 0; i < ida.size(); ++i)
    {
        EXPECT_EQ(ida[i].feet.x, volta[ida.size() - 1 - i].feet.x);
        EXPECT_EQ(ida[i].feet.z, volta[ida.size() - 1 - i].feet.z);
    }
}

// Quem cai em cima de outro ja chega no meio dele. Escorrega para o lado: nao salta.
TEST(CrowdTest, QuemCaiEmCimaEscorregaAosPoucos)
{
    std::vector<Crowded> dois = { { .feet = { 0.0f, 0.0f, 0.0f } }, { .feet = { 0.1f, 1.7f, 0.0f } } };
    for (int i = 0; i < 20; ++i)
    {
        const float antes = noPlano(dois[0].feet, dois[1].feet);
        separate(dois, { kChao });
        ASSERT_LT(noPlano(dois[0].feet, dois[1].feet) - antes, 0.11f) << i;
    }
    EXPECT_GT(noPlano(dois[0].feet, dois[1].feet), 0.75f);
}
