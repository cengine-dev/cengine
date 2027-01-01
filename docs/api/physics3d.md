# physics3d

Gerado por `tools/api.js` da cengine: não edite. Só as assinaturas; o porquê e os casos de borda estão no cabeçalho.

## modules/physics3d/include/cengine/physics3d/World.hpp

Corpos soltos: a caixa que cai, tomba e empilha, o barril que rola, o que voa com a explosao.

```cpp
World fisica;
const BodyId caixa = fisica.add({ .shape = Shape::box({ 0.4f, 0.4f, 0.4f }), .position = { 0, 3, 0 }, .mass = 20 });
...
fisica.step(dt, lugar);                          // `lugar` e o mesmo `Solids` do `walk`
desenharEm(fisica.body(caixa).position, fisica.body(caixa).rotation);
```

**Personagem nao e corpo solto.** Quem anda continua no `walk`, que nao tomba nem escorrega, e empurra as caixas com
o `push`. Tiro tambem nao: e o `sweep`. A ficha de uso esta em `docs/fisica.md`.

```cpp
/// Caixa, bola ou capsula.
struct Shape {
    Vec3 half = { 0.5f, 0.5f, 0.5f }; // na capsula, so o `y`: metade do eixo, ao longo do Y dela
    float radius = 0.0f; // zero: e uma caixa
    static constexpr Shape box(const Vec3& half);
    static constexpr Shape ball(const float radius);
    /// `height` e a altura toda, com as pontas.
    static constexpr Shape capsule(const float height, const float radius);
    constexpr bool isBox() const;
};
struct BodyDesc {
    Shape shape = {};
    Vec3 position = {}; // do centro
    Quat rotation = {};
    Vec3 velocity = {}; // por segundo
    Vec3 spin = {}; // em radianos por segundo, em volta do eixo para onde aponta
    float mass = 10.0f; // em kg
    float friction = 0.6f;
    float bounce = 0.0f; // 0 nao quica, 1 volta com a mesma velocidade
    float damping = 0.05f; // quanto o ar freia, por segundo.
    float spinDamping = 0.3f;
    float rolling = 0.02f; // quanto o chao segura o que rola.
};
/// Um corpo do `World`.
struct BodyId {
    std::uint32_t index = 0xFFFFFFFFu;
    std::uint32_t generation = 0;
};
struct Body {
    Shape shape = {};
    Vec3 position = {};
    Quat rotation = {};
    Vec3 velocity = {};
    Vec3 spin = {};
    float mass = 0.0f;
    bool asleep = false; // parado e fora da conta, ate algo encostar nele
};
/// Uma batida nova, para o som, a poeira e o dano.
struct Hit {
    BodyId body;
    std::optional<BodyId> other; // vazio: bateu no lugar
    Vec3 point = {};
    Vec3 normal = {}; // para fora do `other`
    float speed = 0.0f; // a que velocidade um ia contra o outro
};
struct BodyHit {
    BodyId body;
    RayHit hit;
};
struct WorldSettings {
    Vec3 gravity = { 0.0f, -9.81f, 0.0f };
    float friction = 0.6f; // do chao e das paredes
    float bounce = 0.0f;
    float hitSpeed = 1.0f; // batida mais fraca que isso nao vira um `Hit`
    int substeps = 4; // mais deixa a pilha alta mais firme, e custa quase na proporcao
};
/// Os corpos e o passo deles.
class World {
    explicit World(const WorldSettings& settings = {});
    BodyId add(const BodyDesc& desc);
    void remove(BodyId id); // quem estava apoiado nele acorda
    void clear();
    bool has(BodyId id) const;
    const Body& body(BodyId id) const; // so de quem esta la
    std::size_t size() const;
    std::size_t awake() const; // quantos estao na conta
    std::vector<BodyId> bodies() const;
    /// Um passo.
    void step(float dt, const Solids& solids, std::span<const Mover> movers = {});
    /// Alguem anda contra os corpos, neste passo.
    void push(const Capsule& who, const Vec3& velocity, float strength);
    /// Uma pancada num ponto do mundo: massa vezes a velocidade que se quer dar.
    void impulse(BodyId id, const Vec3& point, const Vec3& amount);
    /// Uma explosao.
    void blast(const Vec3& center, float radius, float amount);
    void setVelocity(BodyId id, const Vec3& velocity, const Vec3& spin = {});
    void place(BodyId id, const Vec3& position, const Quat& rotation = {}); // leva para outro lugar, parado
    /// Acorda quem esta ali.
    void wake(const Aabb& area);
    /// As batidas do ultimo passo.
    std::span<const Hit> hits() const;
    std::optional<BodyHit> raycast(const Ray& ray) const;
    /// Junta as **caixas** a `out`, para o `walk` de quem anda entre elas e para a mira dos inimigos.
    void collectBoxes(std::vector<Obb>& out) const;
};
```
