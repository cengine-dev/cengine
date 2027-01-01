# collision3d

Gerado por `tools/api.js` da cengine: não edite. Só as assinaturas; o porquê e os casos de borda estão no cabeçalho.

## modules/collision3d/include/cengine/collision3d/Carry.hpp

O que se move: elevador, plataforma, porta de correr, prensa.

A cada passo, nesta ordem:

```cpp
Mover anda[] = { { .box = 7, .by = velocidade * dt } };
const Ride r = carry(emPe(corpo), solidos, anda); // 1. leva e empurra os corpos
if (r.squeezedBy)
    ...                                           //    nao coube: o jogo decide
corpo = corpo + r.displacement;
caixas[7] = ...                                   // 2. os blocos andam
walk(...)                                         // 3. os corpos andam, como sempre
```

```cpp
/// Um solido que vai andar neste passo.
struct Mover {
    std::size_t box = 0; // qual, na lista dele
    Vec3 by = {}; // quanto anda **neste passo**, e nao por segundo
    bool turned = false; // a lista e `Solids::turned`, e nao `Solids::boxes`
};
struct Ride {
    Vec3 displacement = {}; // quanto o corpo e levado e empurrado
    std::optional<std::size_t> on; // qual dos `movers` o leva.
    std::optional<std::size_t> squeezedBy; // qual dos `movers` o espreme: ele nao tem para onde ir
};
/// Para onde vai uma capsula em pe quando os blocos em volta dela andam.
Ride carry(const Capsule& capsule, const Solids& solids, std::span<const Mover> movers, float maxSlope = 0.785398f);
/// O mesmo, para todos os corpos de uma vez, e com blocos que **param** diante de quem nao tem para onde ir.
std::vector<Ride> carryOrStop(std::span<const Capsule> capsules, const Solids& solids, std::span<Mover> movers, float maxSlope = 0.785398f);
```

## modules/collision3d/include/cengine/collision3d/Contact.hpp

Duas formas se tocam? E por onde separa-las?

```cpp
struct Contact {
    /// Unitaria.
    Vec3 normal = { 0.0f, 1.0f, 0.0f };
    /// Quanto falta para soltar.
    float depth = 0.0f;
};
std::optional<Contact> contact(const Capsule& a, const Capsule& b);
std::optional<Contact> contact(const Capsule& a, const Aabb& b);
std::optional<Contact> contact(const Capsule& a, const Obb& b);
/// Com o eixo da capsula ja embaixo da superficie, a saida e para cima.
std::optional<Contact> contact(const Capsule& a, const Terrain& b);
```

## modules/collision3d/include/cengine/collision3d/Crowd.hpp

Muita gente no mesmo lugar: quem entrou em quem se afasta.

```cpp
std::vector<Crowded> todos;
for (const Inimigo& i: inimigos)
    todos.push_back({ .feet = i.pes, .radius = 0.4f, .height = 1.8f, .stepHeight = 0.35f, .going = i.andando });
separate(todos, solidos);                       // uma vez por passo, depois de todos andarem
for (std::size_t k = 0; k < inimigos.size(); ++k)
    inimigos[k].pes = todos[k].feet;
```

Ela nao desvia ninguem de ninguem: so desfaz o que ja se encostou.

```cpp
/// Um corpo em pe, no meio dos outros.
struct Crowded {
    Vec3 feet = {}; // onde ficam os pes.
    float radius = 0.4f;
    float height = 1.8f;
    float stepHeight = 0.35f; // o mesmo que se passa ao `walk`
    /// Para onde ele quer ir, de qualquer comprimento.
    Vec3 going = {};
    float gives = 1.0f; // quanto cede, perto do outro.
};
/// Afasta os corpos que estao um dentro do outro, em pe.
void separate(std::span<Crowded> bodies, const Solids& solids, float firmness = 0.5f);
```

## modules/collision3d/include/cengine/collision3d/Feet.hpp

Onde poe os pes quem anda em chao torto. Como se usa: `docs/pes-no-chao.md`.

A animacao foi feita no plano. Isto acha o chao embaixo de cada pe e diz quanto o corpo baixa, para onde vai cada
tornozelo e como o pe se inclina. Quem dobra a perna ate la e o `math3d::bend`.

```cpp
Feet m_pes; // um por corpo
const Feet::Pose p = m_pes.plant(pernas, frente, posicao.y, solidos, dt); // todo quadro, depois da animacao
// desenhe o corpo `p.drop` abaixo, leve cada tornozelo a `p.feet[i].ankle` e incline o pe por `.tilt`
```

```cpp
/// Uma perna como a animacao a deixou, no mundo.
struct Leg {
    Vec3 hip = {};
    Vec3 ankle = {};
    float length = 0.0f; // a coxa mais a canela
};
/// Em metros, para um corpo de 1,8.
struct FeetSettings {
    float toe = 0.20f; // do tornozelo a ponta
    float heel = 0.10f; // do tornozelo ao fim do calcanhar
    float half = 0.09f; // metade da largura do pe
    float up = 0.40f; // ate onde se procura chao acima do corpo.
    float down = 0.45f; // e abaixo.
    float maxSlope = 0.95f; // em radianos.
    float sharpness = 30.0f; // quao depressa um salto do chao, como a quina de um degrau, some do desenho
    float lower = 14.0f; // quao depressa o corpo desce ate o pe alcancar
    float raise = 3.0f; // e quao depressa volta.
    float settle = 12.0f; // quao depressa os pes largam o chao, e voltam a ele
};
/// As medidas de um corpo `times` vezes maior.
FeetSettings scaled(FeetSettings settings, float times);
/// Os pes de **um** corpo.
class Feet {
    static constexpr std::size_t kMost = 4;
    struct Foot {
        Vec3 ankle = {}; // onde o tornozelo tem de estar, no mundo
        math3d::Quat tilt = {}; // por cima da inclinacao que o pe ja tem na animacao
        bool ground = false; // ha chao ao alcance
    };
    struct Pose {
        float drop = 0.0f; // quanto o corpo desce.
        std::array<Foot, kMost> feet = {};
    };
    /// `forward` e para onde o corpo olha, no plano, e `floor` a altura em que ele e desenhado: a que a animacao chama de chao.
    Pose plant(std::span<const Leg> legs, const Vec3& forward, float floor, const Solids& solids, float dt, const FeetSettings& settings = {}, bool standing = true);
    /// O corpo apareceu noutro lugar: o proximo `plant` comeca do que achar la.
    void reset();
};
```

## modules/collision3d/include/cengine/collision3d/Index.hpp

Onde esta cada bloco, para nao perguntar a todos. Num lugar com mais de uns cinquenta blocos, monte um ao
carregar e entregue junto:

```cpp
const Index  indice{ Solids{ caixas, giradas, terreno } };   // uma vez
const Solids lugar{ caixas, giradas, terreno, &indice };     // e dai em diante este
walk(corpo, velocidade, dt, lugar);                          // a mesma resposta, sem olhar os de longe
```

**A resposta e a mesma, bit a bit,** com ele ou sem ele. So o preco muda.

```cpp
/// Uma arvore de caixas: cada galho diz o espaco que os blocos dele ocupam, e o que esta longe se descarta de uma vez.
class Index {
    explicit Index(const Solids& solids);
    /// O bloco `which`, de `solids.boxes` ou de `solids.turned`, mudou de lugar ou de tamanho.
    void update(const Solids& solids, std::size_t which, bool turned = false);
    /// Foi montado com esta quantidade de blocos?
    bool fits(const Solids& solids) const;
    /// Junta a `found`, em ordem, os que tocam `area`, com uma folga de arredondamento.
    void collect(const Aabb& area, std::vector<std::uint32_t>& found) const;
    /// `ask(qual, limite)` para os que um raio engordado em `radius` pode tocar antes de `limite`, e devolve o novo limite.
    template <class Ask> void along(const Vec3& origin, const Vec3& direction, float radius, float limit, Ask&& ask) const;
};
template <class Ask> void Index::along(const Vec3& origin, const Vec3& direction, const float radius, float limit, Ask&& ask) const;
```

## modules/collision3d/include/cengine/collision3d/Manifold.hpp

Onde duas formas se apoiam. O `contact` diz por onde separa-las, e basta para um personagem. Um corpo que tomba
precisa saber tambem **em que pontos** encosta: uma caixa no chao se apoia nos quatro cantos, e e por isso que fica
em pe.

E a base do `physics3d`. Num jogo, quase sempre se usa o `World` dele, e nao isto.

```cpp
struct Manifold {
    struct Point {
        Vec3 at = {}; // no mundo, no meio do caminho entre as duas superficies
        float depth = 0.0f; // quanto uma entrou na outra ali.
    };
    /// Unitaria, e para fora da SEGUNDA forma, como no `Contact`.
    Vec3 normal = { 0.0f, 1.0f, 0.0f };
    std::array<Point, 4> points = {};
    int count = 0;
};
std::optional<Manifold> manifold(const Obb& a, const Obb& b, float margin = 0.0f);
std::optional<Manifold> manifold(const Capsule& a, const Obb& b, float margin = 0.0f);
std::optional<Manifold> manifold(const Capsule& a, const Capsule& b, float margin = 0.0f);
/// Contra um terreno cada ponto tem a sua inclinacao, e por isso a resposta e uma por ponto, com `count` 1.
int manifold(const Obb& a, const Terrain& b, float margin, Manifold* out, int most);
int manifold(const Capsule& a, const Terrain& b, float margin, Manifold* out, int most);
```

## modules/collision3d/include/cengine/collision3d/Raycast.hpp

O que um raio acerta primeiro, numa forma ou num lugar inteiro.

```cpp
struct RayHit {
    float distance = 0.0f; // em unidades de mundo, a partir da origem
    Vec3 point = {};
    Vec3 normal = {}; // unitaria, para fora da forma
};
std::optional<RayHit> raycast(const Ray& ray, const Capsule& capsule);
std::optional<RayHit> raycast(const Ray& ray, const Aabb& box);
std::optional<RayHit> raycast(const Ray& ray, const Obb& box);
std::optional<RayHit> raycast(const Ray& ray, const Terrain& terrain);
/// O mais proximo.
std::optional<RayHit> raycast(const Ray& ray, const Solids& solids);
```

## modules/collision3d/include/cengine/collision3d/Shapes.hpp

As formas da colisao 3D.

```cpp
/// Caixa alinhada aos eixos, pelos dois cantos.
struct Aabb {
    Vec3 min = {};
    Vec3 max = {};
};
/// Uma caixa em qualquer posicao: rampa, muro na diagonal, bloco tombado.
struct Obb {
    Vec3 center = {};
    Vec3 half = {};
    math3d::Quat rotation = {};
};
/// Um terreno: uma grade de pontos vista de cima, cada um com a sua altura.
struct Terrain {
    std::span<const float> heights;
    int columns = 0; // pontos ao longo de X
    int rows = 0; // pontos ao longo de Z
    float cell = 1.0f; // a distancia entre dois pontos vizinhos
    Vec3 origin = {}; // o canto de menor X e Z.
    constexpr bool empty() const;
};
/// A caixa reta em volta de um bloco girado.
Aabb around(const Obb& box);
/// Tudo o que e solido num lugar.
struct Solids {
    std::span<const Aabb> boxes;
    std::span<const Obb> turned;
    Terrain terrain; // vazio, nao custa nada
    const Index* index = nullptr; // opcional.
    template <class Boxes> requires std::convertible_to<const Boxes&, std::span<const Aabb>> Solids(const Boxes& straight, const std::span<const Obb> leaning = {}, const Terrain& ground = {}, const Index* where = nullptr);
};
/// Tudo que esta a ate `radius` do segmento `a`-`b`.
struct Capsule {
    Vec3 a = {};
    Vec3 b = {};
    float radius = 0.0f;
};
/// Uma capsula em pe, com `feet` no chao e `height` de altura total.
constexpr Capsule standing(const Vec3& feet, const float height, const float radius);
struct Ray {
    Vec3 origin = {};
    Vec3 direction = { 0.0f, 0.0f, -1.0f }; // nao precisa ser unitaria
    float maxDistance = std::numeric_limits<float>::infinity();
};
```

## modules/collision3d/include/cengine/collision3d/Slide.hpp

Levar uma capsula pelo mundo, deslizando nas paredes.

```cpp
/// Tenta andar `displacement` e devolve **o deslocamento que coube**.
Vec3 slide(const Capsule& capsule, const Vec3& displacement, const Solids& solids);
```

## modules/collision3d/include/cengine/collision3d/Sweep.hpp

Onde uma esfera que anda em linha reta encosta primeiro. E o raio com
espessura: a bola de fogo, a flecha, tudo que e rapido demais para so olhar
onde esta a cada passo.

```cpp
const Ray passo = { bola, velocidade, length(velocidade) * dt };
if (const auto toque = sweep(passo, kRaio, paredes))
    bola = bola + normalized(velocidade) * toque->distance; // parou encostada
```

Contra um alvo que TAMBEM anda, tire o movimento dele do da esfera: o caminho e
`velocidade - velocidadeDoAlvo`, com o alvo onde estava no comeco do passo.

```cpp
std::optional<RayHit> sweep(const Ray& path, float radius, const Capsule& capsule);
std::optional<RayHit> sweep(const Ray& path, float radius, const Aabb& box);
std::optional<RayHit> sweep(const Ray& path, float radius, const Obb& box);
std::optional<RayHit> sweep(const Ray& path, float radius, const Terrain& terrain);
/// O mais proximo.
std::optional<RayHit> sweep(const Ray& path, float radius, const Solids& solids);
```

## modules/collision3d/include/cengine/collision3d/Terrain.hpp

```cpp
/// A altura do terreno neste lugar, em unidades de mundo: para pousar nele uma arvore, uma pedra, um inimigo que nasce.
std::optional<float> heightAt(const Terrain& terrain, float x, float z);
```

## modules/collision3d/include/cengine/collision3d/Walk.hpp

Um personagem com chao embaixo: anda, sobe escada, cai, pousa e bate a cabeca.

```cpp
queda -= kGravidade * dt;                       // a gravidade e do jogo
const Walk passo = walk(corpo, { vx, queda, vz }, dt, caixas, 0.35f);
posicao = posicao + passo.displacement;
if (passo.grounded && queda < -kQueMachuca) ... // a que velocidade pousou
queda = passo.verticalVelocity;
```

O chao e uma caixa como as outras, uma rampa e uma caixa girada, e um morro e o `Terrain`.

```cpp
struct Walk {
    Vec3 displacement = {}; // o que coube
    float verticalVelocity = 0.0f; // a que entrou, ou zero se pousou ou bateu a cabeca
    bool grounded = false; // ha chao sob os pes no fim.
    float stepped = 0.0f; // da altura que mudou, o que foi degrau, e nao rampa nem queda.
};
/// Leva uma capsula **em pe** (veja `standing`) por `velocity * dt`.
Walk walk(const Capsule& capsule, const Vec3& velocity, float dt, const Solids& solids, float stepHeight = 0.0f, float maxSlope = 0.785398f);
/// Quanto o **desenho** fica acima ou abaixo da posicao, para a escada nao tremer: atraso = stepLag(atraso, passo.stepped, dt); desenhar(posicao + Vec3{ 0, atraso, 0 }); `climbed` e so o que se subiu ou desceu **por degraus**.
float stepLag(float lag, float climbed, float dt, float sharpness = 11.0f);
```
