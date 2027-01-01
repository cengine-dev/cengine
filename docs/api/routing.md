# routing

Gerado por `tools/api.js` da cengine: não edite. Só as assinaturas; o porquê e os casos de borda estão no cabeçalho.

## modules/routing/include/cengine/routing/FlowRouter.hpp

```cpp
/// Mecânica da fachada de navegação de domínio sobre o `IRouter`.
template <typename TFlow> class FlowRouter {
    /// @throws std::invalid_argument se router for nulo.
    explicit FlowRouter(std::shared_ptr<IRouter> router);
    /// O estado atual do router já castado para a máquina de fluxo do jogo.
    const TFlow& current() const;
    /// Agenda a próxima cena (chamado pelas transições da máquina de fluxo); delega para `IRouter::requestState()` — efetivação em duas fases.
    void setNextState(std::unique_ptr<IState> state) const;
};
```

## modules/routing/include/cengine/routing/GameManager.hpp

```cpp
/// Implementação de `core::IGameManager` baseada em roteamento de cenas.
class GameManager : public core::IGameManager {
    explicit GameManager(std::shared_ptr<IRouter> routerService);
    void onEnter() override;
    void render() override;
    void input() override;
    void update(core::Seconds dt) override;
    void onExit() override;
    bool shouldExit() const override;
    void cleanup() override;
};
```

## modules/routing/include/cengine/routing/IRouter.hpp

```cpp
/// Orquestra a navegação entre estados/telas do jogo.
class IRouter {
    /// Agenda a transição para state (efetivada depois, em commitStateChange).
    virtual void requestState(std::unique_ptr<IState> state) = 0;
    /// @return true se há uma troca de estado agendada e ainda não efetivada.
    virtual bool hasPendingStateChange() const = 0;
    /// Efetiva a troca agendada: descarrega a cena atual e promove a próxima.
    virtual void commitStateChange() = 0;
    /// @return o estado atualmente ativo.
    virtual const IState& currentState() const = 0;
    /// Contrato de tempo de vida: a referência retornada é válida apenas até a próxima navegação (commitStateChange), que pode descarregar a cena atual.
    virtual core::IScene& currentScene() = 0;
};
```

## modules/routing/include/cengine/routing/ISceneRepository.hpp

```cpp
/// Provedor de cenas: registro de factories por código de estado, instanciação *lazy*, cache e descarregamento.
class ISceneRepository {
    /// Registra a factory que cria a cena do estado name (instanciação lazy).
    virtual void registerFactory(const std::string& name, std::function<std::unique_ptr<core::IScene>()> factory) = 0;
    /// Contrato de tempo de vida: a referência retornada aponta para dentro do mapa interno de cenas e é invalidada por unloadScene(name)/unloadAll().
    virtual core::IScene& getScene(const std::string& name) = 0;
    /// Descarrega a cena name (será recriada via factory se pedida de novo). @warning Descarregar a cena do estado ATIVO fora do commit de navegação faz a recriação lazy devolver uma instância que não recebe `onEnter()`.
    virtual void unloadScene(const std::string& name) = 0;
    /// Descarrega todas as cenas instanciadas. @warning Mesma restrição de `unloadScene()` quanto à cena ativa.
    virtual void unloadAll() = 0;
};
```

## modules/routing/include/cengine/routing/IState.hpp

```cpp
/// Um estado do jogo, identificado por um código, ao qual corresponde uma cena (`IScene`).
class IState {
    /// Código único do estado; chave da cena correspondente.
    virtual std::string getCode() const = 0;
    /// Nome legível do estado (para logs/depuração).
    virtual std::string getName() const = 0;
};
```

## modules/routing/include/cengine/routing/RouterInMemory.hpp

```cpp
/// `IRouter` em memória: dono da máquina de estados (atual/próximo), apoiado em um `ISceneRepository` que apenas provê cenas.
class RouterInMemory final : public IRouter {
    /// @param sceneRepository provedor de cenas (posse transferida ao router). @param initialState estado ativo no início do loop.
    RouterInMemory(std::unique_ptr<ISceneRepository> sceneRepository, std::unique_ptr<IState> initialState);
    void requestState(std::unique_ptr<IState> state) override;
    bool hasPendingStateChange() const override;
    void commitStateChange() override;
    const IState& currentState() const override;
    core::IScene& currentScene() override;
};
```

## modules/routing/include/cengine/routing/SceneRepository.hpp

```cpp
/// `ISceneRepository` em memória: mapa de factories + cache de cenas instanciadas.
class SceneRepository final : public ISceneRepository {
    void registerFactory(const std::string& name, std::function<std::unique_ptr<core::IScene>()> factory) override;
    core::IScene& getScene(const std::string& name) override;
    void unloadScene(const std::string& name) override;
    void unloadAll() override;
};
```

## modules/routing/include/cengine/routing/SceneStack.hpp

```cpp
/// Cenas EMPILHADAS: overlays que compoem em vez de substituir.
class SceneStack {
    /// Empilha e chama onEnter() na camada nova.
    void push(Layer layer, bool consumesInput = true);
    /// Desempilha o topo, chamando onExit().
    void pop();
    /// Troca a camada de BAIXO mantendo intacto tudo que esta por cima: a que sai recebe onExit(), a que entra recebe onEnter().
    void replaceBottom(Layer layer);
    bool empty() const;
    size_t size() const;
    /// Quem esta recebendo input.
    bool isTop(const core::IScene* layer) const;
    void update(core::Seconds dt);
    void draw();
    /// Do topo para baixo, ate achar a primeira camada que consome input — e SO ela recebe.
    void input();
};
```

## modules/routing/include/cengine/routing/StateCodes.hpp

```cpp
/// Código de estado especial que sinaliza o encerramento do jogo.
inline constexpr std::string_view kExitStateCode{"exit"};
```
