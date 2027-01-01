#pragma once

#include <cengine/core/Time.hpp>

#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

// Quanto tempo cada parte do quadro leva. Serve a qualquer jogo, sem uma linha nele:
//
//     set CENGINE_PROFILE=15            (no Linux: CENGINE_PROFILE=15 ./jogo)
//     Jogo.exe
//
// O jogo roda por 15 segundos, escreve `cengine-profile.txt` na pasta em que esta, e fecha. O laco da engine ja separa
// `window`, `input`, `update`, `render` e `present`. Para abrir uma delas em pedacos, o jogo da nome ao trecho:
//
//     const cengine::core::ProfileScope mede{ "inimigos" };   // dura ate o fim do bloco
//
// Desligado, um trecho custa uma pergunta a uma variavel. A ficha de uso esta em `docs/medir.md`.

namespace cengine::core {

struct ProfileSettings
{
    Seconds     warmup{ 1.0 };  ///< o comeco, que carrega coisas, fica de fora
    Seconds     length{ 15.0 }; ///< depois disso o laco da engine escreve o arquivo e acaba. Zero: so acaba com o jogo
    std::string file = "cengine-profile.txt";
};

/// Um por programa (`profiler()`), e so a linha de execucao que o ligou conta: as outras passam direto.
class Profiler
{
public:
    void start(ProfileSettings settings = {});
    void stop() { m_on = false; }

    [[nodiscard]] bool on() const { return m_on; }
    [[nodiscard]] bool finished() const;
    [[nodiscard]] const ProfileSettings& settings() const { return m_settings; }

    /// Um tempo medido por outro relogio, em milissegundos: o da placa de video, por exemplo. Aparece a parte, porque
    /// nao soma com os do processador.
    void time(std::string_view name, double milliseconds);
    /// Uma quantidade neste quadro: inimigos, desenhos pedidos, blocos.
    void count(std::string_view name, double amount);

    /// O quadro acabou, e levou `total`. O laco da engine ja chama.
    void endFrame(Seconds total);

    /// A tabela, com o que foi medido ate aqui.
    [[nodiscard]] std::string report() const;
    /// Escreve `report()` no arquivo de `settings()`. `false` se nao deu.
    bool save() const;

private:
    friend class ProfileScope;

    enum class Kind : std::uint8_t
    {
        Scope,
        Time,
        Count
    };
    struct Entry
    {
        std::string        name;
        Kind               kind = Kind::Scope;
        int                parent = -1;
        double             now = 0.0; ///< deste quadro
        std::uint64_t      calls = 0; ///< desde que se comecou a contar
        std::vector<float> frames = {}; ///< um por quadro. Falta no comeco se ele so apareceu depois
    };

    int  enter(std::string_view name);
    void leave(int which, double milliseconds);
    int  find(std::string_view name, Kind kind, int parent);
    void branch(std::string& out, int parent, int depth) const;

    bool               m_on = false;
    std::thread::id    m_thread;
    ProfileSettings    m_settings;
    std::vector<Entry> m_entries;
    std::vector<float> m_totals; ///< a duracao de cada quadro
    int                m_open = -1;
    Seconds            m_elapsed{ 0.0 };
};

[[nodiscard]] Profiler& profiler();

/// Mede daqui ate o fim do bloco. Um dentro do outro aparece dentro dele na tabela, e o mesmo nome varias vezes no
/// quadro soma.
class ProfileScope
{
public:
    explicit ProfileScope(const std::string_view name)
    {
        if (profiler().on())
        {
            m_which = profiler().enter(name);
            m_from = std::chrono::steady_clock::now();
        }
    }
    ~ProfileScope()
    {
        if (m_which >= 0)
        {
            profiler().leave(m_which, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - m_from).count());
        }
    }
    ProfileScope(const ProfileScope&) = delete;
    ProfileScope& operator=(const ProfileScope&) = delete;

private:
    int                                   m_which = -1;
    std::chrono::steady_clock::time_point m_from;
};

} // namespace cengine::core
