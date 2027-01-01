# navigation3d

Gerado por `tools/api.js` da cengine: não edite. Só as assinaturas; o porquê e os casos de borda estão no cabeçalho.

## modules/navigation3d/include/cengine/navigation3d/Follower.hpp

Um corpo atras de um destino que anda. Pergunta o caminho de tempos em tempos, e no meio
segue os pontos:

```cpp
seguidor.tick(dt);                                         // todo passo, ande ou nao
if (const auto mira = seguidor.aim(mapa, pes, jogador))
    ... // um passo na direcao de `mira`, com o `walk`
else
    ... // chegou, ou esta o mais perto que da
```

```cpp
struct Follower {
    float interval = 0.2f; // de quanto em quanto tempo pergunta de novo, em segundos
    float arrive = 0.05f; // a esta distancia de um ponto, no plano, vai para o proximo
    /// Quanto falta para perguntar.
    float wait = 0.0f;
    Path path = {};
    std::size_t next = 0; // a qual ponto do caminho vai
    void tick(const float dt);
    /// Onde mirar agora.
    std::optional<Vec3> aim(const NavMap& map, const Vec3& feet, const Vec3& goal);
};
```

## modules/navigation3d/include/cengine/navigation3d/NavMap.hpp

Por onde um corpo pode andar, tirado so do que e solido na colisao:

```cpp
const NavMap mapa{ caixas, { .radius = 0.4f, .height = 1.8f, .stepHeight = 0.35f } };
const Path caminho = mapa.path(inimigo, jogador);
for (const Vec3& ponto: caminho.points)
    ... // ande ate ele, e depois ao proximo
```

Para perseguir quem anda, use o `Follower`.

```cpp
/// O corpo que vai andar.
struct Walker {
    float radius = 0.4f;
    float height = 1.8f;
    float stepHeight = 0.35f; // o mesmo que se passa ao `walk`
    float maxSlope = 0.785398f; // o mesmo que se passa ao `walk`: a rampa mais inclinada que ele sobe, em radianos
};
/// Um lugar onde o corpo fica em pe.
struct Spot {
    Vec3 position = {}; // onde ficam os pes
    std::array<uint32_t, 8> neighbours = {}; // aonde se vai e de onde se volta andando, ou `kNone`
    uint32_t island = 0; // dois lugares se alcancam se estao na mesma
};
struct Path {
    /// Por onde ir, em linha reta de um ao outro, sem o ponto de partida.
    std::vector<Vec3> points;
    bool reaches = false; // chega mesmo ao destino?
};
class NavMap {
    static constexpr uint32_t kNone = 0xffffffffu;
    /// Olha um ponto a cada `cellSize`, nos dois lados.
    NavMap(const collision3d::Solids& solids, const Walker& walker, float cellSize = 0.2f);
    /// O mundo mudou, mas so dentro de `where`: uma porta fechou, uma ponte sumiu.
    void refresh(const collision3d::Solids& solids, const collision3d::Aabb& where);
    std::span<const Spot> spots() const;
    uint32_t islands() const;
    /// O lugar mais perto de quem esta com os pes ali, a ate uma celula e um degrau.
    uint32_t nearest(const Vec3& feet) const;
    /// Por onde ir de um ponto a outro.
    Path path(const Vec3& from, const Vec3& to) const;
    /// Ate onde se anda de `from` em linha reta para `to`, visto de cima.
    std::optional<Vec3> straight(const Vec3& from, const Vec3& to) const;
};
```

## modules/navigation3d/include/cengine/navigation3d/Surround.hpp

Muitos atras de um so: em vez de todos no mesmo ponto, em fila, cada um vai para um lado dele.

```cpp
const std::vector<Vec3> lugares = surround(mapa, jogador, pes);     // os pes de todos os que perseguem
for (std::size_t i = 0; i < inimigos.size(); ++i)
    const auto mira = inimigos[i].trajeto.aim(mapa, pes[i], lugares[i]); // o `Follower` de sempre
```

Nada fica guardado, e ninguem tem lugar marcado. Cada um mira o meio do espaco entre os dois vizinhos dele
na roda: um so vai direto, e oito que chegam juntos abrem para os dois lados ate fechar o circulo, sem se
cruzarem.

```cpp
struct SurroundSettings {
    float distance = 1.6f; // do meio do alvo ao meio de quem o cerca
    float gap = 0.9f; // o menor espaco entre dois na roda.
    float turn = 1.0f; // quanto da roda se contorna de uma vez, em radianos.
};
/// Para onde cada um vai agora.
std::vector<Vec3> surround(const NavMap& map, const Vec3& target, std::span<const Vec3> bodies, const SurroundSettings& settings = {});
```

## modules/navigation3d/include/cengine/navigation3d/Turns.hpp

A vez de cada um: dos muitos que querem golpear, so alguns golpeiam juntos.

```cpp
std::vector<Turn> vezes(inimigos.size());             // uma por corpo, guardada de um passo ao outro
vezes[i].wants = perto && descansado || golpeando;    // cada um diz se quer
takeTurns(vezes, 2, dt);                              // uma vez por passo
if (vezes[i].has) ...                                 // este pode
```

```cpp
struct Turn {
    bool wants = false; // quer a vez agora, ou ainda a esta usando.
    bool has = false; // esta com ela
    float waited = 0.0f; // ha quanto tempo a quer sem te-la, em segundos
};
/// Da a vez a quem espera ha mais tempo, ate `atOnce` ao todo.
inline void takeTurns(const std::span<Turn> turns, const std::size_t atOnce, const float dt);
```
