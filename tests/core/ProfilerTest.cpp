#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <cengine/core/EngineManager.hpp>
#include <cengine/core/Profiler.hpp>
#include <mock/MockGameManager.hpp>
#include <mock/MockWindowManager.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <thread>

using namespace cengine::core;
using testing::NiceMock;
using testing::Return;

namespace {

class ProfilerTest : public testing::Test
{
protected:
    void TearDown() override { profiler().stop(); }

    /// Os numeros da linha `name`, ou vazio. O nome conta com o recuo.
    static std::vector<double> numbers(const std::string& report, const std::string& name)
    {
        std::istringstream lines(report);
        for (std::string line; std::getline(lines, line);)
        {
            if (line.rfind(name + " ", 0) == 0)
            {
                std::istringstream  rest(line.substr(name.size()));
                std::vector<double> all;
                for (double n; rest >> n;)
                {
                    all.push_back(n);
                }
                return all;
            }
        }
        return {};
    }
};

} // namespace

TEST_F(ProfilerTest, DesligadoNaoGuardaNada)
{
    profiler().start();
    profiler().stop();
    {
        const ProfileScope s{ "nada" };
        profiler().count("nada", 3);
    }
    profiler().endFrame(Seconds{ 2.0 });
    EXPECT_EQ(profiler().report().find("nada"), std::string::npos);
}

TEST_F(ProfilerTest, OTrechoDeDentroApareceDentroEOMesmoNomeSoma)
{
    profiler().start({ .warmup = Seconds{ 0.0 } });
    for (int q = 0; q < 3; ++q)
    {
        {
            const ProfileScope fora{ "fora" };
            for (int i = 0; i < 2; ++i)
            {
                const ProfileScope dentro{ "dentro" };
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
        }
        profiler().endFrame(Seconds{ 0.016 });
    }
    const auto fora = numbers(profiler().report(), "  fora");
    const auto dentro = numbers(profiler().report(), "    dentro");
    ASSERT_EQ(fora.size(), 6u);
    ASSERT_EQ(dentro.size(), 6u);
    EXPECT_NEAR(dentro[5] * 2.0, dentro[0], 0.002); // a ultima coluna e por vez
    EXPECT_GE(dentro[1], 4.0); // as duas vezes do quadro
    EXPECT_GE(fora[0], dentro[0]);
}

TEST_F(ProfilerTest, OsNumerosDaTabela)
{
    profiler().start({ .warmup = Seconds{ 0.0 } });
    for (int q = 1; q <= 100; ++q)
    {
        profiler().count("corpos", q);
        if (q > 50)
        {
            profiler().time("gpu", 2.0); // so na segunda metade
        }
        profiler().endFrame(Seconds{ q == 100 ? 0.020 : 0.010 });
    }
    const std::string r = profiler().report();
    EXPECT_THAT(numbers(r, "corpos"), testing::ElementsAre(50.5, 51, 95, 99, 100));
    EXPECT_NEAR(numbers(r, "gpu").at(0), 1.0, 1e-6);
    EXPECT_NEAR(numbers(r, "quadro").at(4), 20.0, 1e-4);
    EXPECT_NE(r.find("quadros 100"), std::string::npos);
    EXPECT_NE(r.find("acima de 16.7 ms: 1\n"), std::string::npos);
}

TEST_F(ProfilerTest, OComecoFicaDeFora)
{
    profiler().start({ .warmup = Seconds{ 1.0 }, .length = Seconds{ 1.0 } });
    for (int q = 0; q < 10; ++q)
    {
        profiler().count("corpos", q < 5 ? 1000 : 1);
        EXPECT_FALSE(profiler().finished());
        profiler().endFrame(Seconds{ 0.2 });
    }
    EXPECT_TRUE(profiler().finished());
    EXPECT_EQ(numbers(profiler().report(), "corpos").at(4), 1);
}

TEST_F(ProfilerTest, OutraLinhaDeExecucaoNaoConta)
{
    profiler().start({ .warmup = Seconds{ 0.0 } });
    std::thread{ [] {
        const ProfileScope s{ "ajudante" };
        profiler().count("ajudante", 1);
    } }.join();
    profiler().endFrame(Seconds{ 0.016 });
    EXPECT_EQ(profiler().report().find("ajudante"), std::string::npos);
}

// O jogo nao sabe de nada: basta a variavel. O laco mede, escreve e fecha sozinho.
TEST_F(ProfilerTest, ComAVariavelOLacoMedeEscreveEFecha)
{
    const auto pasta = std::filesystem::temp_directory_path() / "cengine-profiler-test";
    std::filesystem::create_directories(pasta);
    const auto antes = std::filesystem::current_path();
    std::filesystem::current_path(pasta);
#ifdef _WIN32
    _putenv_s("CENGINE_PROFILE", "2");
#else
    setenv("CENGINE_PROFILE", "2", 1);
#endif

    auto janela = std::make_unique<NiceMock<MockWindowManager>>();
    auto jogo = std::make_unique<NiceMock<MockGameManager>>();
    ON_CALL(*janela, shouldClose()).WillByDefault(Return(false));
    ON_CALL(*jogo, shouldExit()).WillByDefault(Return(false));
    EXPECT_CALL(*jogo, cleanup()).Times(1);
    double agora = 0.0;
    auto   motor = EngineManager::owned(std::move(janela), std::move(jogo), EngineManager::kDefaultFixedDt,
                                        EngineManager::kDefaultMaxFrameTime, [&agora] {
                                          agora += 0.02;
                                          return EngineManager::TimePoint{ std::chrono::duration_cast<EngineManager::Clock::duration>(Seconds{ agora }) };
                                      });
    motor.start();

#ifdef _WIN32
    _putenv_s("CENGINE_PROFILE", "");
#else
    unsetenv("CENGINE_PROFILE");
#endif
    std::stringstream lido;
    lido << std::ifstream("cengine-profile.txt").rdbuf();
    std::filesystem::current_path(antes);
    std::filesystem::remove_all(pasta);

    EXPECT_FALSE(profiler().on());
    EXPECT_NEAR(agora, 3.0, 0.1); // 1 s de comeco, e os 2 pedidos
    for (const char* parte: { "  window", "  input", "  update", "  render", "  present" })
    {
        EXPECT_EQ(numbers(lido.str(), parte).size(), 6u) << parte;
    }
}

// Quem dirige o proprio laco liga e le por conta propria.
TEST_F(ProfilerTest, NoModoHospedadoTambem)
{
    auto jogo = std::make_unique<NiceMock<MockGameManager>>();
    auto motor = EngineManager::hosted(std::move(jogo));
    profiler().start({ .warmup = Seconds{ 0.0 } });
    for (int i = 0; i < 11; ++i)
    {
        (void)motor.frame(Seconds{ 1.0 / 60.0 });
    }
    EXPECT_NE(profiler().report().find("quadros 10,"), std::string::npos) << profiler().report();
    EXPECT_EQ(numbers(profiler().report(), "  update").size(), 6u);
}
