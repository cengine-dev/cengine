#include <cengine/core/EngineManager.hpp>
#include <cengine/core/Profiler.hpp>

#include <cstdlib>
#include <stdexcept>
#include <utility>

#include "Profiler.inl"

namespace cengine::core {
namespace {

/// `CENGINE_PROFILE=15` no ambiente: mede por 15 segundos. Ver `Profiler.hpp`.
void profileIfAsked() {
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4996) // o `getenv` do padrao, lido uma vez, antes de haver outra linha de execucao
#endif
    const char* const asked = std::getenv("CENGINE_PROFILE");
#ifdef _MSC_VER
#pragma warning(pop)
#endif
    const double seconds = asked ? std::atof(asked) : 0.0;
    if (seconds > 0.0 && !profiler().on()) {
        profiler().start({.length = Seconds{seconds}});
    }
}

} // namespace

EngineManager EngineManager::owned(std::unique_ptr<IWindowManager> windowManager,
                                   std::unique_ptr<IGameManager> gameManager,
                                   const Seconds fixedDt,
                                   const Seconds maxFrameTime,
                                   ClockNowFn clockNow) {
    if (!windowManager) {
        throw std::invalid_argument("EngineManager::owned: windowManager must not be null "
                                    "(no engine window? use EngineManager::hosted)");
    }
    return EngineManager{std::move(windowManager), std::move(gameManager),
                         fixedDt, maxFrameTime, std::move(clockNow)};
}

EngineManager EngineManager::hosted(std::unique_ptr<IGameManager> gameManager,
                                    const Seconds fixedDt,
                                    const Seconds maxFrameTime) {
    // Sem janela por desenho: o host é dono de janela/pump/pacing. O relógio
    // não é consultado em frame() — o tempo vem por parâmetro.
    return EngineManager{nullptr, std::move(gameManager),
                         fixedDt, maxFrameTime, Clock::now};
}

EngineManager::EngineManager(std::unique_ptr<IWindowManager> windowManager,
                             std::unique_ptr<IGameManager> gameManager,
                             const Seconds fixedDt,
                             const Seconds maxFrameTime,
                             ClockNowFn clockNow) : m_windowManager(std::move(windowManager)),
                                                    m_gameManager(std::move(gameManager)),
                                                    m_fixedDt(fixedDt),
                                                    m_maxFrameTime(maxFrameTime),
                                                    m_clockNow(std::move(clockNow)),
                                                    m_isRunning(false) {
    if (!m_gameManager) {
        throw std::invalid_argument("EngineManager: gameManager must not be null");
    }
    if (m_fixedDt <= Seconds{0}) {
        throw std::invalid_argument("EngineManager: fixedDt must be positive");
    }
    if (m_maxFrameTime <= Seconds{0}) {
        throw std::invalid_argument("EngineManager: maxFrameTime must be positive");
    }
}

void EngineManager::start() {
    if (!m_windowManager) {
        throw std::logic_error("EngineManager: start() is the owned mode; a hosted() engine "
                               "is driven by the host via frame(dt)");
    }
    profileIfAsked(); // antes da janela: medindo, a plataforma pode nao esperar a tela
    m_windowManager->init();

    m_isRunning = true;
    run();
}

void EngineManager::cleanup() {
    m_gameManager->cleanup();

    // A janela existe apenas no modo próprio; numa engine hosted() o
    // teardown de janela é do host.
    if (m_windowManager) {
        m_windowManager->cleanup();
    }
}

bool EngineManager::frame(Seconds frameTime) {
    if (!m_windowManager) {
        profiler().endFrame(frameTime); // o anterior. No modo proprio quem fecha e o run(), antes da janela
    }
    // Teto anti-espiral: um quadro muito lento não pode gerar passos de
    // simulação suficientes para deixar o próximo quadro ainda mais lento.
    // (Se o host clampa o dt dele antes, os dois clamps se compõem.)
    if (frameTime > m_maxFrameTime) {
        frameTime = m_maxFrameTime;
    }

    m_gameManager->onEnter();
    {
        const ProfileScope timed{"input"};
        m_gameManager->input();
    }

    // Fixed timestep: consome o tempo acumulado em passos de dt constante
    // (0..N chamadas por quadro; o resto fica para o próximo quadro).
    for (m_accumulator += frameTime; m_accumulator >= m_fixedDt; m_accumulator -= m_fixedDt) {
        const ProfileScope timed{"update"};
        m_gameManager->update(m_fixedDt);
    }

    // O render acontece mesmo num quadro sem passos de update.
    {
        const ProfileScope timed{"render"};
        m_gameManager->render();
    }
    m_gameManager->onExit();

    return !m_gameManager->shouldExit();
}

void EngineManager::run() {
    // O modo próprio é um consumidor de frame(): mede o tempo, atualiza a
    // janela e delega o quadro — mesma lógica nos dois modos (ver task 15).
    // Só start() chega aqui, e start() garante a janela (modo próprio).
    TimePoint previous = m_clockNow();

    while (m_isRunning) {
        const TimePoint now = m_clockNow();
        const Seconds frameTime = now - previous;
        previous = now;

        // A janela é da engine apenas no modo próprio; no hospedado ela é do
        // host — por isso update()/present() ficam fora de frame(). present()
        // roda mesmo no último quadro (shouldExit): o que foi desenhado é
        // apresentado antes do cleanup.
        profiler().endFrame(frameTime);
        {
            const ProfileScope timed{"window"};
            m_windowManager->update();
        }

        m_isRunning = frame(frameTime);

        {
            const ProfileScope timed{"present"};
            m_windowManager->present();
        }

        // A janela tem voz para encerrar, e ela e ouvida DEPOIS do present:
        // o quadro que ja foi desenhado e apresentado antes de sair, mesma
        // regra do shouldExit do jogo.
        if (m_windowManager->shouldClose() || profiler().finished()) {
            m_isRunning = false;
        }
    }
    if (profiler().on()) {
        profiler().save();
        profiler().stop();
    }
    cleanup();
}

} // namespace cengine::core
