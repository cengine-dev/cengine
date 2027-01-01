# core

Gerado por `tools/api.js` da cengine: não edite. Só as assinaturas; o porquê e os casos de borda estão no cabeçalho.

## core/include/cengine/core/EngineManager.hpp

```cpp
/// O coração da engine: o game loop, com *fixed timestep*.
class EngineManager {
    static constexpr Seconds kDefaultFixedDt{1.0 / 60.0};
    static constexpr Seconds kDefaultMaxFrameTime{0.25};
    /// Modo próprio: a engine é dona da janela e do loop (`start()`).
    static EngineManager owned(std::unique_ptr<IWindowManager> windowManager, std::unique_ptr<IGameManager> gameManager, Seconds fixedDt = kDefaultFixedDt, Seconds maxFrameTime = kDefaultMaxFrameTime, ClockNowFn clockNow = Clock::now);
    /// Modo hospedado: o host é dono da janela e do loop (`frame(dt)`).
    static EngineManager hosted(std::unique_ptr<IGameManager> gameManager, Seconds fixedDt = kDefaultFixedDt, Seconds maxFrameTime = kDefaultMaxFrameTime);
    /// Inicializa a janela e entra no game loop.
    void start();
    /// Modo hospedado: executa UM quadro completo — `onEnter()` → `input()` → `update(fixedDt)` 0..N vezes (consumindo frameTime no acumulador interno, com o clamp de `maxFrameTime`) → `render()` → `onExit()`.
    bool frame(Seconds frameTime);
    /// Libera recursos do jogo e da janela.
    void cleanup();
};
```

## core/include/cengine/core/IGameManager.hpp

```cpp
/// Ponte entre o game loop da engine e as regras/telas do jogo.
class IGameManager {
    /// Ativa/entra na cena atual.
    virtual void onEnter() = 0;
    /// Renderiza a cena atual.
    virtual void render() = 0;
    /// Processa a entrada do usuário na cena atual.
    virtual void input() = 0;
    /// Avança a simulação em dt.
    virtual void update(Seconds dt) = 0;
    /// Trata a saída da cena atual e efetiva uma eventual troca de estado.
    virtual void onExit() = 0;
    /// Libera recursos do jogo.
    virtual void cleanup() = 0;
    /// @return true quando o jogo pediu para encerrar; para o game loop.
    virtual bool shouldExit() const = 0;
};
```

## core/include/cengine/core/IScene.hpp

```cpp
/// Uma tela/estado renderizável do jogo (menu, gameplay, game over...).
class IScene {
    /// Inicialização única da cena (carregar recursos, montar objetos).
    virtual void onEnter() = 0;
    /// Avança a simulação da cena em dt (animações, timers, física...).
    virtual void update(Seconds dt) = 0;
    /// Desenha o quadro atual.
    virtual void draw() = 0;
    /// Processa entrada do usuário.
    virtual void input() = 0;
    /// Finalização da cena (liberar recursos).
    virtual void onExit() = 0;
};
```

## core/include/cengine/core/IWindowManager.hpp

```cpp
/// Abstrai a janela/plataforma gráfica sobre a qual o jogo roda.
class IWindowManager {
    /// Cria/inicializa a janela e o contexto gráfico.
    virtual void init() = 0;
    /// Início do quadro: eventos de SO e preparo do desenho (em GPU: adquirir a imagem do swapchain, abrir o command buffer).
    virtual void update() = 0;
    /// Fim do quadro: fecha e apresenta o que as fases desenharam (em GPU: endCmd, submit, queuePresent; no terminal: imprimir a tela — ou vazio).
    virtual void present() = 0;
    /// A PLATAFORMA pede para encerrar — o usuário fechou a janela (o X, o alt-F4, o gerenciador de janelas).
    virtual bool shouldClose() const;
    /// Destrói a janela e libera recursos gráficos.
    virtual void cleanup() = 0;
};
```

## core/include/cengine/core/Profiler.hpp

Quanto tempo cada parte do quadro leva. Serve a qualquer jogo, sem uma linha nele:

```cpp
set CENGINE_PROFILE=15            (no Linux: CENGINE_PROFILE=15 ./jogo)
Jogo.exe
```

O jogo roda por 15 segundos, escreve `cengine-profile.txt` na pasta em que esta, e fecha. O laco da engine ja separa
`window`, `input`, `update`, `render` e `present`. Para abrir uma delas em pedacos, o jogo da nome ao trecho:

```cpp
struct ProfileSettings {
    Seconds warmup{ 1.0 }; // o comeco, que carrega coisas, fica de fora
    Seconds length{ 15.0 }; // depois disso o laco da engine escreve o arquivo e acaba.
    std::string file = "cengine-profile.txt";
};
/// Um por programa (`profiler()`), e so a linha de execucao que o ligou conta: as outras passam direto.
class Profiler {
    void start(ProfileSettings settings = {});
    void stop();
    bool on() const;
    bool finished() const;
    const ProfileSettings& settings() const;
    /// Um tempo medido por outro relogio, em milissegundos: o da placa de video, por exemplo.
    void time(std::string_view name, double milliseconds);
    /// Uma quantidade neste quadro: inimigos, desenhos pedidos, blocos.
    void count(std::string_view name, double amount);
    /// O quadro acabou, e levou `total`.
    void endFrame(Seconds total);
    /// A tabela, com o que foi medido ate aqui.
    std::string report() const;
    /// Escreve `report()` no arquivo de `settings()`.
    bool save() const;
};
Profiler& profiler();
/// Mede daqui ate o fim do bloco.
class ProfileScope {
    explicit ProfileScope(const std::string_view name);
    ~ProfileScope();
};
```

## core/include/cengine/core/Time.hpp

```cpp
/// Duração em segundos (ponto flutuante) usada no contrato de tempo do loop.
```
