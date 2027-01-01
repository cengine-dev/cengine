#pragma once

#include <cengine/collision3d/Carry.hpp>
#include <cengine/collision3d/Index.hpp>
#include <cengine/collision3d/Manifold.hpp>
#include <cengine/collision3d/Raycast.hpp>
#include <cengine/math3d/Math.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

// Corpos soltos: a caixa que cai, tomba e empilha, o barril que rola, o que voa com a explosao.
//
//     World fisica;
//     const BodyId caixa = fisica.add({ .shape = Shape::box({ 0.4f, 0.4f, 0.4f }), .position = { 0, 3, 0 }, .mass = 20 });
//     ...
//     fisica.step(dt, lugar);                          // `lugar` e o mesmo `Solids` do `walk`
//     desenharEm(fisica.body(caixa).position, fisica.body(caixa).rotation);
//
// **Personagem nao e corpo solto.** Quem anda continua no `walk`, que nao tomba nem escorrega, e empurra as caixas com
// o `push`. Tiro tambem nao: e o `sweep`. A ficha de uso esta em `docs/fisica.md`.

namespace cengine::physics3d {

using collision3d::Aabb;
using collision3d::Capsule;
using collision3d::Mover;
using collision3d::Obb;
using collision3d::Ray;
using collision3d::RayHit;
using collision3d::Solids;
using math3d::Quat;
using math3d::Vec3;

/// Caixa, bola ou capsula. O centro de massa e o meio.
struct Shape
{
    Vec3  half = { 0.5f, 0.5f, 0.5f }; ///< na capsula, so o `y`: metade do eixo, ao longo do Y dela
    float radius = 0.0f;               ///< zero: e uma caixa

    [[nodiscard]] static constexpr Shape box(const Vec3& half) { return { half, 0.0f }; }
    [[nodiscard]] static constexpr Shape ball(const float radius) { return { {}, radius }; }
    /// `height` e a altura toda, com as pontas. Barril, tronco, garrafa.
    [[nodiscard]] static constexpr Shape capsule(const float height, const float radius)
    {
        return { { 0.0f, height > 2.0f * radius ? height * 0.5f - radius : 0.0f, 0.0f }, radius };
    }
    [[nodiscard]] constexpr bool isBox() const { return radius <= 0.0f; }
};

struct BodyDesc
{
    Shape shape = {};
    Vec3  position = {}; ///< do centro
    Quat  rotation = {};
    Vec3  velocity = {}; ///< por segundo
    Vec3  spin = {};     ///< em radianos por segundo, em volta do eixo para onde aponta
    float mass = 10.0f;  ///< em kg
    float friction = 0.6f;
    float bounce = 0.0f;      ///< 0 nao quica, 1 volta com a mesma velocidade
    float damping = 0.05f;    ///< quanto o ar freia, por segundo. Para o giro, `spinDamping`
    float spinDamping = 0.3f;
    float rolling = 0.02f;    ///< quanto o chao segura o que rola. Com zero, uma bola nao para
};

/// Um corpo do `World`. O numero de quem saiu nao volta a valer: `World::has` diz se ele ainda esta la.
struct BodyId
{
    std::uint32_t index = 0xFFFFFFFFu;
    std::uint32_t generation = 0;

    friend bool operator==(const BodyId&, const BodyId&) = default;
};

struct Body
{
    Shape shape = {};
    Vec3  position = {};
    Quat  rotation = {};
    Vec3  velocity = {};
    Vec3  spin = {};
    float mass = 0.0f;
    bool  asleep = false; ///< parado e fora da conta, ate algo encostar nele
};

/// Uma batida nova, para o som, a poeira e o dano.
struct Hit
{
    BodyId                body;
    std::optional<BodyId> other;  ///< vazio: bateu no lugar
    Vec3                  point = {};
    Vec3                  normal = {}; ///< para fora do `other`
    float                 speed = 0.0f; ///< a que velocidade um ia contra o outro
};

struct BodyHit
{
    BodyId body;
    RayHit hit;
};

struct WorldSettings
{
    Vec3  gravity = { 0.0f, -9.81f, 0.0f };
    float friction = 0.6f; ///< do chao e das paredes
    float bounce = 0.0f;
    float hitSpeed = 1.0f; ///< batida mais fraca que isso nao vira um `Hit`
    int   substeps = 4;    ///< mais deixa a pilha alta mais firme, e custa quase na proporcao
};

/// Os corpos e o passo deles. Com os mesmos pedidos na mesma ordem, o resultado e o mesmo, bit a bit, no mesmo programa.
class World
{
public:
    explicit World(const WorldSettings& settings = {}) : m_settings(settings) {}

    BodyId add(const BodyDesc& desc);
    void   remove(BodyId id); ///< quem estava apoiado nele acorda
    void   clear();

    [[nodiscard]] bool        has(BodyId id) const;
    [[nodiscard]] const Body& body(BodyId id) const; ///< so de quem esta la
    [[nodiscard]] std::size_t size() const { return m_count; }
    [[nodiscard]] std::size_t awake() const; ///< quantos estao na conta
    [[nodiscard]] std::vector<BodyId> bodies() const;

    /// Um passo. Use sempre o mesmo `dt`, o do laco da engine.
    ///
    /// `movers`: os blocos do lugar que vao andar neste passo, os mesmos do `carry`. Chame **antes** de anda-los, e os
    /// corpos vao junto.
    void step(float dt, const Solids& solids, std::span<const Mover> movers = {});

    /// Alguem anda contra os corpos, neste passo. `strength` em newtons: 400 empurra uma caixa de 60 kg, e uma de 200
    /// nao sai do lugar. Chame antes do `step`, com a velocidade que ele **quer**, e nao a que a parede deixou.
    void push(const Capsule& who, const Vec3& velocity, float strength);

    /// Uma pancada num ponto do mundo: massa vezes a velocidade que se quer dar. Fora do centro, tambem gira.
    void impulse(BodyId id, const Vec3& point, const Vec3& amount);
    /// Uma explosao: `amount` para quem esta no centro, e nada a partir de `radius`. Nao olha se ha parede no caminho.
    void blast(const Vec3& center, float radius, float amount);
    void setVelocity(BodyId id, const Vec3& velocity, const Vec3& spin = {});
    void place(BodyId id, const Vec3& position, const Quat& rotation = {}); ///< leva para outro lugar, parado

    /// Acorda quem esta ali. Preciso quando um bloco do lugar **some ou muda** sem passar pelos `movers`.
    void wake(const Aabb& area);

    /// As batidas do ultimo passo.
    [[nodiscard]] std::span<const Hit> hits() const { return m_hits; }

    [[nodiscard]] std::optional<BodyHit> raycast(const Ray& ray) const;

    /// Junta as **caixas** a `out`, para o `walk` de quem anda entre elas e para a mira dos inimigos. Bolas e capsulas
    /// ficam de fora.
    void collectBoxes(std::vector<Obb>& out) const;

private:
    struct Slot
    {
        Body          body;
        std::uint32_t generation = 0;
        bool          used = false;
        Vec3          inverseInertia = {}; ///< nos eixos do corpo
        float         inverseMass = 0.0f;
        float         friction = 0.0f;
        float         bounce = 0.0f;
        float         damping = 0.0f;
        float         spinDamping = 0.0f;
        float         rolling = 0.0f;
        float         extent = 0.0f; ///< do centro ao ponto mais longe
        float         quiet = 0.0f;  ///< ha quanto tempo quase nao se mexe
        std::uint32_t island = 0;    ///< com quem ele dormiu
    };
    struct Point
    {
        Vec3  at = {};
        Vec3  local = {}; ///< visto do corpo `a`: por ele se reconhece o ponto no passo seguinte
        float depth = 0.0f;
        float normalImpulse = 0.0f;
        Vec3  friction = {}; ///< o impulso do atrito, no plano
    };
    struct Touch
    {
        std::uint64_t        key = 0; ///< quem com quem
        std::uint32_t        a = 0;
        std::uint32_t        b = 0; ///< `kPlace` quando e o lugar
        Vec3                 normal = {};
        Vec3                 groundVelocity = {};
        Vec3                 rolling = {};
        std::array<Point, 4> points = {};
        int                  count = 0;
        bool                 fresh = true; ///< nao estavam encostados no passo anterior
    };
    struct Pusher
    {
        Capsule who;
        Vec3    velocity;
        float   strength;
    };
    class Solver; // em Solver.hpp

    static constexpr std::uint32_t kPlace = 0xFFFFFFFFu;

    [[nodiscard]] Slot&       slot(BodyId id);
    [[nodiscard]] const Slot& slot(BodyId id) const;
    [[nodiscard]] BodyId      idOf(std::uint32_t index) const { return { index, m_slots[index].generation }; }

    void refit(std::uint32_t index, float dt); ///< o espaco que ele pode ocupar neste passo
    void wakeOne(std::uint32_t index);
    void findTouches(float dt, const Solids& solids, std::span<const Mover> movers);
    void touchBodies(std::uint32_t a, float dt);
    void touchPlace(std::uint32_t a, float dt, const Solids& solids, std::span<const Mover> movers);
    void remember(Touch& touch) const;
    void sleepTogether(float dt);

    WorldSettings              m_settings;
    std::vector<Slot>          m_slots;
    std::vector<std::uint32_t> m_free;
    std::size_t                m_count = 0;
    std::uint32_t              m_lastIsland = 0;

    std::vector<Aabb>          m_spaces; ///< um por vaga. Vaga vazia: um ponto longe de tudo
    collision3d::Index         m_index;
    int                        m_sinceBuilt = 0;
    std::vector<std::uint32_t> m_awake;
    std::vector<char>          m_done; ///< quem ja procurou os vizinhos neste passo
    std::vector<std::uint32_t> m_found;
    std::vector<std::uint32_t> m_near; ///< os blocos do lugar perto de um corpo

    std::vector<Touch>  m_touches;
    std::vector<Touch>  m_before; ///< os do passo anterior, em ordem de `key`
    std::vector<Pusher> m_pushers;
    std::vector<Hit>    m_hits;
};

} // namespace cengine::physics3d
