# anim

Gerado por `tools/api.js` da cengine: não edite. Só as assinaturas; o porquê e os casos de borda estão no cabeçalho.

## modules/anim/include/cengine/anim/Animator.hpp

cengine::anim (task 25): a maquina de CLIP DE ANIMACAO dirigida pelo tempo —
clip atual + frame + acumulador; troca de clip zera; so ciclos multiframe
avancam. Extraida das copias identicas do mario-bros (@ 8dfbb90,
`src/mario/anim/PlayerAnimator.cpp`) e do zelda (@ 3a3abda,
`src/zelda/anim/HeroAnimator.cpp`): o nucleo dos dois era o MESMO codigo,
ate na cadencia (2 frames a 0.12s).

O que NAO subiu (o corte da task 25): a SELECAO do clip (Idle/Walk/Jump no
mario por estado fisico; Idle/Walk/Attack no zelda por acao — a maquina de
estados que ESCOLHE e vocabulario de cada jogo), o facing/espelho e a tabela
de regioes do atlas (do jogo, como decidido no forgesprite). E o
contra-exemplo do spaceinvaders continua valendo: quem anima por regra de
dominio (a pose derivada do passo da marcha) simplesmente nao linka este
modulo — opt-in, ADR 0001.

```cpp
/// O id de um clip no CATALOGO DO JOGO.
/// A forma de um clip: quantos frames e a cadencia.
struct ClipDesc {
    int frameCount = 1; // >= 1
    double frameTime = 0.0; // segundos por frame (ciclos multiframe)
    /// `false` = toca uma vez e TRAVA no ultimo frame (explosao, impacto, porta abrindo).
    bool loop = true;
};
/// O cursor: recebe o clip DESEJADO (que o jogo escolheu pelos fatos dele) e o dt, e responde "que frame e agora".
class Animator {
    /// A tabela de clips do jogo (indice = ClipId do catalogo dele).
    explicit Animator(std::vector<ClipDesc> clips, ClipId initial = 0);
    /// Avanca um passo.
    void update(double dt, ClipId desired);
    /// Acucar para o enum do JOGO.
    template <typename Clip> requires std::is_enum_v<Clip> void update(const double dt, const Clip desired);
    ClipId clip() const;
    /// Frame ATUAL dentro do clip (0..frameCount-1).
    int frame() const;
    /// `true` quando um clip que NAO cicla ja passou por todos os frames.
    bool finished() const;
    /// Acucar de leitura para o enum do jogo.
    template <typename Clip> requires std::is_enum_v<Clip> Clip clipAs() const;
};
```
