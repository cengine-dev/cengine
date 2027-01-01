# input

Gerado por `tools/api.js` da cengine: não edite. Só as assinaturas; o porquê e os casos de borda estão no cabeçalho.

## modules/input/include/cengine/input/Key.hpp

```cpp
/// O vocabulario de teclado que as CENAS falam.
enum class Key {
    None, // nenhuma tecla pendente
    Up,
    Down,
    Left,
    Right,
    Space,
    Enter,
    Escape,
    Backspace,
    Char, // caractere imprimivel — ver KeyEvent::character
    Other, // tecla que a plataforma reconheceu mas o jogo nao nomeia
};
struct KeyEvent {
    Key key = Key::None;
    char character = '\0'; // valido quando key == Key::Char
};
```

## modules/input/include/cengine/input/Keyboard.hpp

```cpp
/// O CONTRATO de teclado entre a plataforma (que captura) e as cenas (que consomem) — o mecanismo que os jogos vinham copiando em cada ponte.
class Keyboard {
    /// Teto da fila.
    static constexpr size_t kQueueMax = 32;
    /// **Quantas teclas esta porta ja jogou fora**, desde sempre.
    uint32_t dropped() const;
    void pushKey(KeyEvent event);
    /// Publica o estado segurado de UMA tecla.
    void pushHeldKey(Key key, bool held);
    /// O mesmo, para uma letra ou um numero.
    void pushHeldKey(char key, bool held);
    /// Solta todas as teclas seguradas.
    void clearHeldKeys();
    /// Consome no maximo um evento.
    KeyEvent readKey();
    bool isHeld(Key key) const;
    /// `isHeld('w')`.
    bool isHeld(char key) const;
    /// Conveniencia para eixos: -1 com so `negative` segurada, +1 com so `positive`, 0 nos demais casos (nenhuma, ou as duas).
    float heldAxis(Key negative, Key positive) const;
    /// `heldAxis('a', 'd')`.
    float heldAxis(char negative, char positive) const;
};
```

## modules/input/include/cengine/input/Mouse.hpp

```cpp
/// Botao do ponteiro.
enum class MouseButton { None, Left, Right, };
/// Um clique, com a posicao DO MOMENTO em que aconteceu.
struct MouseClick {
    MouseButton button = MouseButton::None;
    float x = 0.0f;
    float y = 0.0f;
};
/// Um gesto de ARRASTAR em andamento.
struct DragState {
    bool active = false;
    float startX = 0.0f; // onde o botao foi apertado
    float startY = 0.0f;
    float x = 0.0f; // onde o ponteiro esta agora
    float y = 0.0f;
};
/// Um gesto que TERMINOU: as duas pontas, juntas.
struct Drop {
    bool happened = false;
    float startX = 0.0f;
    float startY = 0.0f;
    float x = 0.0f;
    float y = 0.0f;
};
/// O CONTRATO de ponteiro entre a plataforma (que captura) e as cenas (que consomem) — irmao do `Keyboard`, e pelas mesmas razoes.
class Mouse {
    /// Teto das filas.
    static constexpr size_t kQueueMax = 16;
    /// **Quantos gestos esta porta ja jogou fora**, desde sempre — cliques e `Drop` somados.
    uint32_t dropped() const;
    /// Onde o ponteiro esta.
    void pushPosition(float x, float y);
    void pushClick(MouseClick click);
    /// Comeca um gesto de arrastar (o botao desceu).
    void pushDown(float x, float y);
    /// Termina o gesto e enfileira o `Drop` (o botao subiu).
    void pushUp(float x, float y);
    /// Cancela o gesto em andamento SEM gerar `Drop`: a janela perdeu o foco, ou alguem tomou a captura do ponteiro, e o "soltou" pode nunca chegar.
    void cancelDrag();
    /// Se o ponteiro esta PRESO a janela, escondido.
    void pushCaptured(bool captured);
    /// Quanto o mouse andou, em passos do aparelho.
    void pushMotion(float right, float down);
    /// A cena quer o ponteiro preso?
    bool wantsCapture() const;
    float x() const;
    float y() const;
    /// Consome no maximo um clique.
    MouseClick readClick();
    /// O gesto em andamento.
    DragState drag() const;
    /// Consome no maximo um gesto terminado.
    Drop readDrop();
    /// Pede o ponteiro preso, para olhar em volta, ou o devolve.
    void capture(bool wanted);
    /// Preso agora.
    bool isCaptured() const;
    /// Quanto o mouse andou desde a ultima leitura, em passos do aparelho: direita e BAIXO crescem.
    struct Motion {
        float right = 0.0f;
        float down = 0.0f;
    };
    Motion readMotion();
};
```
