// A vez de cada um (task 73).

#include <cengine/navigation3d/Turns.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

using namespace cengine::navigation3d;

TEST(TurnsTest, NuncaPassaDoLimiteETodosTemAVez)
{
    std::vector<Turn>  vezes(8);
    std::vector<int>   golpes(8, 0);
    std::vector<float> falta(8, 0.0f);
    for (Turn& v: vezes)
    {
        v.wants = true;
    }
    constexpr float kDt = 1.0f / 60.0f;
    for (int i = 0; i < 60 * 40; ++i)
    {
        takeTurns(vezes, 2, kDt);
        ASSERT_EQ(std::ranges::count_if(vezes, &Turn::has), 2) << i; // com tanta gente, nunca sobra
        for (std::size_t k = 0; k < vezes.size(); ++k)
        {
            vezes[k].wants = true;
            if (vezes[k].has && (falta[k] += kDt) >= 0.7f)
            {
                ++golpes[k];
                falta[k] = 0.0f;
                vezes[k].wants = false; // acabou: vai para o fim da fila
            }
        }
    }
    const auto [menos, mais] = std::ranges::minmax(golpes);
    EXPECT_GE(menos, 10);
    EXPECT_LE(mais - menos, 1);
}

TEST(TurnsTest, QuemEsperaHaMaisTempoVaiPrimeiro)
{
    std::vector<Turn> vezes(3);
    vezes[0].wants = true;
    takeTurns(vezes, 1, 0.1f);
    EXPECT_TRUE(vezes[0].has);
    vezes[2].wants = true;
    takeTurns(vezes, 1, 0.1f);
    vezes[1].wants = true;
    takeTurns(vezes, 1, 0.1f);
    vezes[0].wants = false;
    takeTurns(vezes, 1, 0.1f);
    EXPECT_FALSE(vezes[0].has);
    EXPECT_FALSE(vezes[1].has);
    EXPECT_TRUE(vezes[2].has);
}

TEST(TurnsTest, DiminuirOLimiteNaoCortaQuemJaTem)
{
    std::vector<Turn> vezes(3, { .wants = true });
    takeTurns(vezes, 3, 0.1f);
    takeTurns(vezes, 1, 0.1f);
    EXPECT_EQ(std::ranges::count_if(vezes, &Turn::has), 3);
    vezes[0].wants = vezes[1].wants = false;
    takeTurns(vezes, 1, 0.1f);
    EXPECT_TRUE(vezes[2].has);
    EXPECT_EQ(std::ranges::count_if(vezes, &Turn::has), 1);
}

TEST(TurnsTest, ComZeroNinguemTem)
{
    std::vector<Turn> vezes(2, { .wants = true });
    takeTurns(vezes, 0, 0.1f);
    EXPECT_EQ(std::ranges::count_if(vezes, &Turn::has), 0);
    takeTurns({}, 2, 0.1f);
}
