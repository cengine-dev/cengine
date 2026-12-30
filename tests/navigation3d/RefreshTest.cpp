#include <cengine/navigation3d/NavMap.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

// Um pedaco do mapa refeito quando o mundo muda.

namespace {

using namespace cengine::navigation3d;
using namespace cengine::collision3d;
using namespace cengine::math3d;

constexpr Aabb kChao = { { -7.0f, -0.3f, -7.0f }, { 7.0f, 0.0f, 7.0f } };

struct Mundo
{
    std::vector<Aabb> retas = { kChao };
    std::vector<Obb>  giradas = {};

    [[nodiscard]] Solids solidos() const { return { retas, giradas }; }
};

/// A caixa reta em volta de um bloco girado, com folga.
Aabb emVolta(const Obb& b)
{
    const float r = length(b.half);
    return { b.center - Vec3{ r, r, r }, b.center + Vec3{ r, r, r } };
}

/// Os mesmos lugares, com os mesmos numeros, as mesmas ligacoes e as mesmas ilhas.
void iguais(const NavMap& refeito, const NavMap& doZero, const std::string& onde)
{
    ASSERT_EQ(refeito.spots().size(), doZero.spots().size()) << onde;
    ASSERT_EQ(refeito.islands(), doZero.islands()) << onde;
    for (std::size_t i = 0; i < doZero.spots().size(); ++i)
    {
        const Spot& a = refeito.spots()[i];
        const Spot& b = doZero.spots()[i];
        ASSERT_EQ(length(a.position - b.position), 0.0f) << onde << ", lugar " << i;
        ASSERT_EQ(a.neighbours, b.neighbours) << onde << ", lugar " << i << " em " << b.position.x << ' ' << b.position.z;
        ASSERT_EQ(a.island, b.island) << onde << ", lugar " << i;
    }
}

/// O que `spots()` nao mostra aparece nos caminhos.
void mesmosCaminhos(const NavMap& refeito, const NavMap& doZero, std::mt19937& sorte)
{
    const auto n = doZero.spots().size();
    for (int i = 0; i < 12 && n > 0; ++i)
    {
        const Vec3 de = doZero.spots()[sorte() % n].position;
        const Vec3 ate = doZero.spots()[sorte() % n].position;
        const Path a = refeito.path(de, ate);
        const Path b = doZero.path(de, ate);
        ASSERT_EQ(a.reaches, b.reaches);
        ASSERT_EQ(a.points.size(), b.points.size());
        for (std::size_t p = 0; p < a.points.size(); ++p)
        {
            ASSERT_EQ(length(a.points[p] - b.points[p]), 0.0f);
        }
    }
}

} // namespace

TEST(RefreshTest, OPedacoRefeitoFicaIgualAoMapaDoZero)
{
    std::mt19937 sorte(31);
    const auto   entre = [&](const float a, const float b) { return std::uniform_real_distribution<float>(a, b)(sorte); };
    int          trocas = 0;
    for (int rodada = 0; rodada < 12; ++rodada)
    {
        Mundo        mundo;
        const Walker corpo = { .radius = rodada % 3 == 2 ? 0.7f : 0.4f };
        const float  celula = rodada % 2 ? 0.25f : 0.2f;
        NavMap       mapa{ mundo.solidos(), corpo, celula };
        for (int i = 0; i < 24; ++i)
        {
            // Entra um bloco, ou sai um, em qualquer lugar: degrau, muro, ponte, rampa.
            Aabb onde;
            const bool sai = i % 3 == 2;
            const bool girado = rodada % 2 == 1 && i % 2 == 1;
            if (sai && girado && !mundo.giradas.empty())
            {
                const auto qual = sorte() % mundo.giradas.size();
                onde = emVolta(mundo.giradas[qual]);
                mundo.giradas.erase(mundo.giradas.begin() + static_cast<std::ptrdiff_t>(qual));
            }
            else if (sai && mundo.retas.size() > 1)
            {
                const auto qual = 1 + sorte() % (mundo.retas.size() - 1);
                onde = mundo.retas[qual];
                mundo.retas.erase(mundo.retas.begin() + static_cast<std::ptrdiff_t>(qual));
            }
            else if (girado)
            {
                const Obb b = { { entre(-5, 5), entre(0, 0.6f), entre(-5, 5) }, { entre(0.3f, 2), 0.2f, entre(0.3f, 1.5f) },
                                fromAxisAngle({ 0, 1, 0 }, entre(0, 6)) * fromAxisAngle({ 1, 0, 0 }, entre(0, 0.9f)) };
                onde = emVolta(b);
                mundo.giradas.push_back(b);
            }
            else
            {
                const Vec3  meio = { entre(-6, 6), 0.0f, entre(-6, 6) };
                const float base = i % 4 == 0 ? entre(1.7f, 2.2f) : 0.0f;
                const float alto = i % 4 == 1 ? entre(0.1f, 0.5f) : entre(0.5f, 1.5f);
                onde = { { meio.x - entre(0.1f, 1.5f), base, meio.z - entre(0.1f, 1.5f) },
                         { meio.x + entre(0.1f, 1.5f), base + alto, meio.z + entre(0.1f, 1.5f) } };
                onde.min = { std::max(onde.min.x, -7.0f), onde.min.y, std::max(onde.min.z, -7.0f) };
                onde.max = { std::min(onde.max.x, 7.0f), onde.max.y, std::min(onde.max.z, 7.0f) };
                mundo.retas.push_back(onde);
            }
            // Um bloco girado para fora do chao aumentaria o mapa do zero, e nao este.
            if (girado && (onde.min.x < -7 || onde.min.z < -7 || onde.max.x > 7 || onde.max.z > 7) && !sai)
            {
                mundo.giradas.pop_back();
                continue;
            }
            mapa.refresh(mundo.solidos(), onde);
            if (i % 4 == 3) // o do zero e caro
            {
                const NavMap doZero{ mundo.solidos(), corpo, celula };
                iguais(mapa, doZero, "rodada " + std::to_string(rodada) + ", troca " + std::to_string(i));
                if (HasFatalFailure())
                {
                    return;
                }
                mesmosCaminhos(mapa, doZero, sorte);
            }
            ++trocas;
        }
    }
    EXPECT_GT(trocas, 200);
}

TEST(RefreshTest, APonteSomeEVolta)
{
    // Dois patamares de 2 m, uma ponte entre eles e uma escada em cada um.
    std::vector<Aabb> semPonte = { kChao, { { -7, 0, -6 }, { -3, 2, 0 } }, { { 3, 0, -6 }, { 7, 2, 0 } } };
    for (int i = 0; i < 9; ++i)
    {
        const float alto = 0.2f * static_cast<float>(i + 1);
        const float z = 3.6f - 0.4f * static_cast<float>(i);
        semPonte.push_back({ { -6, 0, 0 }, { -4, alto, z } });
        semPonte.push_back({ { 4, 0, 0 }, { 6, alto, z } });
    }
    const Aabb        ponte = { { -3, 1.8f, -4 }, { 3, 2, -2 } };
    std::vector<Aabb> comPonte = semPonte;
    comPonte.push_back(ponte);

    NavMap       mapa{ comPonte, Walker{} };
    const NavMap antes = mapa;
    const Vec3   de = { -5, 2, -3 };
    const Vec3   ate = { 5, 2, -3 };
    const auto   andar = [&] {
        const Path  p = mapa.path(de, ate);
        float       anda = 0.0f;
        Vec3        em = de;
        for (const Vec3& ponto: p.points)
        {
            anda += length(ponto - em);
            em = ponto;
        }
        EXPECT_TRUE(p.reaches);
        return anda;
    };
    EXPECT_NEAR(andar(), 10.0f, 0.1f);
    mapa.refresh(semPonte, ponte);
    iguais(mapa, NavMap{ semPonte, Walker{} }, "sem a ponte");
    EXPECT_GT(andar(), 18.0f); // pelas escadas
    EXPECT_EQ(mapa.nearest({ 0, 2, -3 }), NavMap::kNone);
    mapa.refresh(comPonte, ponte);
    iguais(mapa, antes, "com a ponte de volta");
    EXPECT_NEAR(andar(), 10.0f, 0.1f);
}

TEST(RefreshTest, ForaDoMapaOuVazioNaoMudaNada)
{
    const std::vector<Aabb> chao = { kChao };
    NavMap                  mapa{ chao, Walker{} };
    const NavMap            antes = mapa;
    mapa.refresh(chao, { { 100, 0, 100 }, { 101, 1, 101 } });
    mapa.refresh(chao, { { -101, 0, 0 }, { -100, 1, 1 } });
    mapa.refresh(chao, { { 0, 0, 0 }, { 1, 1, 1 } }); // nada mudou
    iguais(mapa, antes, "nada mudou");

    NavMap vazio{ std::vector<Aabb>{}, Walker{} };
    vazio.refresh(chao, kChao);
    EXPECT_TRUE(vazio.spots().empty());

    // O mundo todo de uma vez.
    std::vector<Aabb> muro = chao;
    muro.push_back({ { -7, 0, -0.1f }, { 7, 2, 0.1f } });
    mapa.refresh(muro, kChao);
    iguais(mapa, NavMap{ muro, Walker{} }, "tudo");
    EXPECT_EQ(mapa.islands(), 3u); // um lado, o outro, e o topo do muro
}
