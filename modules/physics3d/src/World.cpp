#include <cengine/physics3d/World.hpp>

#include <cengine/collision3d/Sweep.hpp>

#include "Solver.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <numeric>

namespace cengine::physics3d {
namespace {

using namespace math3d;
using collision3d::Manifold;
using collision3d::manifold;

constexpr float         kMargin = 0.02f;      // ja conta como apoio, mesmo sem encostar
constexpr float         kSamePoint = 0.05f;   // o ponto do passo anterior mais perto que isso e o mesmo
constexpr float         kStill = 0.05f;       // m/s: abaixo disso ele esta quase parado
constexpr float         kTwitch = 0.25f;      // m/s
constexpr float         kSleepAfter = 0.5f;   // s
constexpr int           kRebuild = 32;        // passos ate montar o indice de novo
constexpr std::uint32_t kGround = 0xFFFFFFFEu; // o terreno, no lugar do numero do bloco

std::uint64_t keyOf(const std::uint32_t a, const std::uint32_t b, const bool place)
{
    return (static_cast<std::uint64_t>(a) << 33) | (static_cast<std::uint64_t>(place ? 1 : 0) << 32) | b;
}

bool overlap(const Aabb& a, const Aabb& b)
{
    return a.min.x <= b.max.x && a.max.x >= b.min.x && a.min.y <= b.max.y && a.max.y >= b.min.y && a.min.z <= b.max.z && a.max.z >= b.min.z;
}

Aabb grown(const Aabb& box, const float by) { return { box.min - Vec3{ by, by, by }, box.max + Vec3{ by, by, by } }; }

Obb asBox(const Body& b) { return { b.position, b.shape.half, b.rotation }; }
Obb asBox(const Aabb& b) { return { (b.min + b.max) * 0.5f, (b.max - b.min) * 0.5f, {} }; }

Capsule asCapsule(const Body& b)
{
    const Vec3 up = rotate(b.rotation, { 0.0f, b.shape.half.y, 0.0f });
    return { b.position - up, b.position + up, b.shape.radius };
}

std::optional<Manifold> flipped(std::optional<Manifold> m)
{
    if (m)
    {
        m->normal = -m->normal;
    }
    return m;
}

std::optional<Manifold> between(const Body& a, const Body& b, const float margin)
{
    if (a.shape.isBox())
    {
        return b.shape.isBox() ? manifold(asBox(a), asBox(b), margin) : flipped(manifold(asCapsule(b), asBox(a), margin));
    }
    return b.shape.isBox() ? manifold(asCapsule(a), asBox(b), margin) : manifold(asCapsule(a), asCapsule(b), margin);
}

/// O ponto esta dentro do bloco, ou na superficie?
bool inside(const Vec3& p, const Obb& box)
{
    const Vec3      d = rotate(inverse(box.rotation), p - box.center);
    constexpr float kTouch = 0.001f;
    return std::fabs(d.x) <= box.half.x + kTouch && std::fabs(d.y) <= box.half.y + kTouch && std::fabs(d.z) <= box.half.z + kTouch;
}

/// O inverso da inercia, nos eixos do corpo.
Vec3 inverseInertiaOf(const Shape& s, const float mass)
{
    if (s.isBox())
    {
        const Vec3 h = { s.half.x * s.half.x, s.half.y * s.half.y, s.half.z * s.half.z };
        return { 3.0f / (mass * (h.y + h.z)), 3.0f / (mass * (h.x + h.z)), 3.0f / (mass * (h.x + h.y)) };
    }
    // Um cilindro e duas meias bolas, com a massa dividida pelo volume.
    const float r2 = s.radius * s.radius;
    const float height = 2.0f * s.half.y;
    const float tube = height / (height + 4.0f / 3.0f * s.radius) * mass;
    const float ends = mass - tube;
    const float around = tube * r2 * 0.5f + ends * r2 * 0.4f;
    const float across = tube * (r2 * 0.25f + height * height / 12.0f) + ends * (r2 * 0.4f + height * height * 0.25f + height * s.radius * 0.375f);
    return { 1.0f / across, 1.0f / around, 1.0f / across };
}

} // namespace

World::Slot& World::slot(const BodyId id) { return m_slots[id.index]; }
const World::Slot& World::slot(const BodyId id) const { return m_slots[id.index]; }

bool World::has(const BodyId id) const
{
    return id.index < m_slots.size() && m_slots[id.index].used && m_slots[id.index].generation == id.generation;
}

const Body& World::body(const BodyId id) const { return slot(id).body; }

std::size_t World::awake() const
{
    return static_cast<std::size_t>(std::ranges::count_if(m_slots, [](const Slot& s) { return s.used && !s.body.asleep; }));
}

std::vector<BodyId> World::bodies() const
{
    std::vector<BodyId> all;
    all.reserve(m_count);
    for (std::uint32_t i = 0; i < m_slots.size(); ++i)
    {
        if (m_slots[i].used)
        {
            all.push_back(idOf(i));
        }
    }
    return all;
}

BodyId World::add(const BodyDesc& desc)
{
    std::uint32_t index = static_cast<std::uint32_t>(m_slots.size());
    if (!m_free.empty())
    {
        index = m_free.back();
        m_free.pop_back();
    }
    else
    {
        m_slots.emplace_back();
        m_spaces.emplace_back();
    }
    Slot& s = m_slots[index];
    s.used = true;
    s.body = { desc.shape, desc.position, desc.rotation, desc.velocity, desc.spin, std::max(desc.mass, 0.001f), false };
    s.inverseMass = 1.0f / s.body.mass;
    s.inverseInertia = inverseInertiaOf(desc.shape, s.body.mass);
    s.friction = desc.friction;
    s.bounce = desc.bounce;
    s.damping = desc.damping;
    s.spinDamping = desc.spinDamping;
    s.rolling = desc.shape.isBox() ? 0.0f : desc.rolling;
    s.extent = desc.shape.isBox() ? length(desc.shape.half) : desc.shape.half.y + desc.shape.radius;
    s.quiet = 0.0f;
    ++m_count;
    refit(index, 0.0f);
    m_sinceBuilt = kRebuild; // o indice nao o conhece
    return idOf(index);
}

void World::remove(const BodyId id)
{
    if (!has(id))
    {
        return;
    }
    Slot& s = slot(id);
    s.used = false;
    ++s.generation;
    m_free.push_back(id.index);
    --m_count;
    // Os apoios dele saem ja: a vaga pode ter outro dono antes do proximo passo.
    std::erase_if(m_touches, [&](const Touch& t) { return t.a == id.index || t.b == id.index; });
    wake(grown(m_spaces[id.index], kMargin));
}

void World::clear()
{
    for (const BodyId id: bodies())
    {
        remove(id);
    }
    m_touches.clear();
    m_hits.clear();
    m_pushers.clear();
}

void World::wakeOne(const std::uint32_t index)
{
    Slot& s = m_slots[index];
    s.quiet = 0.0f;
    if (!s.body.asleep)
    {
        return;
    }
    const std::uint32_t island = s.island;
    for (std::uint32_t i = 0; i < m_slots.size(); ++i)
    {
        Slot& other = m_slots[i];
        if (other.used && other.body.asleep && other.island == island)
        {
            other.body.asleep = false;
            other.quiet = 0.0f;
            m_awake.push_back(i);
        }
    }
}

void World::wake(const Aabb& area)
{
    for (std::uint32_t i = 0; i < m_slots.size(); ++i)
    {
        if (m_slots[i].used && overlap(m_spaces[i], area))
        {
            wakeOne(i);
        }
    }
}

void World::push(const Capsule& who, const Vec3& velocity, const float strength)
{
    if (dot(velocity, velocity) <= 0.0f || strength <= 0.0f)
    {
        return;
    }
    m_pushers.push_back({ who, velocity, strength });
    const float reach = who.radius + kMargin;
    const Vec3  low = { std::min(who.a.x, who.b.x), std::min(who.a.y, who.b.y), std::min(who.a.z, who.b.z) };
    const Vec3  high = { std::max(who.a.x, who.b.x), std::max(who.a.y, who.b.y), std::max(who.a.z, who.b.z) };
    wake(grown({ low, high }, reach));
}

void World::impulse(const BodyId id, const Vec3& point, const Vec3& amount)
{
    if (!has(id))
    {
        return;
    }
    wakeOne(id.index);
    Slot&      s = slot(id);
    const Vec3 turn = rotate(inverse(s.body.rotation), cross(point - s.body.position, amount));
    const Vec3 k = s.inverseInertia;
    s.body.velocity = s.body.velocity + amount * s.inverseMass;
    s.body.spin = s.body.spin + rotate(s.body.rotation, { turn.x * k.x, turn.y * k.y, turn.z * k.z });
}

void World::blast(const Vec3& center, const float radius, const float amount)
{
    for (const BodyId id: bodies())
    {
        const Body& b = slot(id).body;
        // No ponto dela mais perto do centro, e nao no meio: por isso ela sai girando.
        const Vec3  local = rotate(inverse(b.rotation), center - b.position);
        const Vec3  reach = b.shape.half + Vec3{ b.shape.radius, b.shape.radius, b.shape.radius };
        const Vec3  near = { std::clamp(local.x, -reach.x, reach.x), std::clamp(local.y, -reach.y, reach.y), std::clamp(local.z, -reach.z, reach.z) };
        const Vec3  point = b.position + rotate(b.rotation, near);
        const float distance = length(point - center);
        if (distance < radius)
        {
            const Vec3 away = b.position - center;
            const Vec3 way = dot(away, away) > 0.0001f ? normalized(away) : Vec3{ 0.0f, 1.0f, 0.0f };
            impulse(id, point, way * (amount * (1.0f - distance / radius)));
        }
    }
}

void World::setVelocity(const BodyId id, const Vec3& velocity, const Vec3& spin)
{
    if (has(id))
    {
        wakeOne(id.index);
        slot(id).body.velocity = velocity;
        slot(id).body.spin = spin;
    }
}

void World::place(const BodyId id, const Vec3& position, const Quat& rotation)
{
    if (has(id))
    {
        wake(grown(m_spaces[id.index], kMargin)); // ele, e quem estava em cima
        Body& b = slot(id).body;
        b.position = position;
        b.rotation = rotation;
        b.velocity = {};
        b.spin = {};
        refit(id.index, 0.0f);
        m_sinceBuilt = kRebuild;
    }
}

void World::collectBoxes(std::vector<Obb>& out) const
{
    for (const Slot& s: m_slots)
    {
        if (s.used && s.body.shape.isBox())
        {
            out.push_back(asBox(s.body));
        }
    }
}

std::optional<BodyHit> World::raycast(const Ray& ray) const
{
    std::optional<BodyHit> best;
    Ray                    left = ray;
    for (std::uint32_t i = 0; i < m_slots.size(); ++i)
    {
        if (!m_slots[i].used)
        {
            continue;
        }
        const Body& b = m_slots[i].body;
        const auto  hit = b.shape.isBox() ? collision3d::raycast(left, asBox(b)) : collision3d::raycast(left, asCapsule(b));
        if (hit && (!best || hit->distance < best->hit.distance))
        {
            best = BodyHit{ idOf(i), *hit };
            left.maxDistance = hit->distance;
        }
    }
    return best;
}

void World::refit(const std::uint32_t index, const float dt)
{
    const Slot& s = m_slots[index];
    const Body& b = s.body;
    Aabb        space;
    if (b.shape.isBox())
    {
        space = around(asBox(b));
    }
    else
    {
        const Capsule c = asCapsule(b);
        space = grown({ { std::min(c.a.x, c.b.x), std::min(c.a.y, c.b.y), std::min(c.a.z, c.b.z) },
                        { std::max(c.a.x, c.b.x), std::max(c.a.y, c.b.y), std::max(c.a.z, c.b.z) } },
                      c.radius);
    }
    // Com o que ele pode andar e girar neste passo, a gravidade junto.
    m_spaces[index] = grown(space, kMargin + (length(b.velocity + m_settings.gravity * dt) + length(b.spin) * s.extent) * dt);
}

void World::remember(Touch& touch) const
{
    const auto from = std::ranges::lower_bound(m_before, touch.key, {}, &Touch::key);
    const Body& a = m_slots[touch.a].body;
    for (int i = 0; i < touch.count; ++i)
    {
        Point& p = touch.points[static_cast<std::size_t>(i)];
        p.local = rotate(inverse(a.rotation), p.at - a.position);
        float best = kSamePoint * kSamePoint;
        for (auto old = from; old != m_before.end() && old->key == touch.key; ++old)
        {
            touch.fresh = false;
            touch.rolling = old->rolling;
            for (int k = 0; k < old->count; ++k)
            {
                const Point& q = old->points[static_cast<std::size_t>(k)];
                if (const float d = dot(q.local - p.local, q.local - p.local); d < best)
                {
                    best = d;
                    p.normalImpulse = q.normalImpulse;
                    p.friction = q.friction - touch.normal * dot(q.friction, touch.normal);
                }
            }
        }
    }
}

void World::touchBodies(const std::uint32_t a, const float dt)
{
    m_found.clear();
    m_index.collect(m_spaces[a], m_found);
    for (const std::uint32_t b: m_found)
    {
        if (b == a || !m_slots[b].used || m_done[b] || !overlap(m_spaces[a], m_spaces[b]))
        {
            continue;
        }
        const Body& one = m_slots[a].body;
        const Body& two = m_slots[b].body;
        const float turning = (length(one.spin) * m_slots[a].extent + length(two.spin) * m_slots[b].extent) * dt;
        const auto  m = between(one, two, kMargin + length(one.velocity - two.velocity) * dt + turning);
        if (!m)
        {
            continue;
        }
        if (two.asleep)
        {
            wakeOne(b);
        }
        Touch t;
        t.key = keyOf(a, b, false);
        t.a = a;
        t.b = b;
        if (a > b) // um par tem um nome so, seja quem for que o achou
        {
            t.key = keyOf(b, a, false);
            t.a = b;
            t.b = a;
        }
        t.normal = a > b ? -m->normal : m->normal;
        t.count = m->count;
        for (std::size_t i = 0; i < static_cast<std::size_t>(m->count); ++i)
        {
            t.points[i].at = m->points[i].at;
            t.points[i].depth = m->points[i].depth;
        }
        remember(t);
        m_touches.push_back(t);
    }
}

void World::touchPlace(const std::uint32_t a, const float dt, const Solids& solids, const std::span<const Mover> movers)
{
    const Slot& s = m_slots[a];
    const Body& body = s.body;
    const Aabb& space = m_spaces[a];
    const auto  straight = static_cast<std::uint32_t>(solids.boxes.size());
    const auto  boxAt = [&](const std::uint32_t i) { return i < straight ? asBox(solids.boxes[i]) : solids.turned[i - straight]; };

    m_near.clear();
    if (solids.index && solids.index->fits(solids))
    {
        solids.index->collect(space, m_near);
    }
    else
    {
        for (std::uint32_t i = 0; i < straight; ++i)
        {
            if (overlap(space, solids.boxes[i]))
            {
                m_near.push_back(i);
            }
        }
        for (std::uint32_t i = 0; i < solids.turned.size(); ++i)
        {
            const Obb&  o = solids.turned[i];
            const Vec3  d = o.center - (space.min + space.max) * 0.5f;
            const float reach = length(o.half) + length(space.max - space.min) * 0.5f;
            if (dot(d, d) <= reach * reach)
            {
                m_near.push_back(straight + i);
            }
        }
    }

    const Vec3  fall = (body.velocity + m_settings.gravity * dt) * dt;
    const float turning = length(body.spin) * s.extent * dt;
    const auto  keep = [&](const Manifold& m, const std::uint32_t which, const Vec3& groundVelocity) {
        Touch t;
        t.key = keyOf(a, which, true);
        t.a = a;
        t.b = kPlace;
        t.normal = m.normal;
        t.groundVelocity = groundVelocity;
        for (int i = 0; i < m.count; ++i)
        {
            const Manifold::Point& p = m.points[static_cast<std::size_t>(i)];
            // Encostado num bloco cuja face esta tapada por outro bloco: e a emenda do piso, e nao uma quina.
            const Vec3 beyond = p.at + m.normal * (0.5f * std::max(p.depth, 0.0f) + 0.01f);
            const bool seam = which != kGround && std::ranges::any_of(m_near, [&](const std::uint32_t other) {
                return other != which && inside(beyond, boxAt(other));
            });
            if (!seam)
            {
                t.points[static_cast<std::size_t>(t.count)].at = p.at;
                t.points[static_cast<std::size_t>(t.count++)].depth = p.depth;
            }
        }
        if (t.count > 0)
        {
            remember(t);
            m_touches.push_back(t);
        }
    };

    for (const std::uint32_t i: m_near)
    {
        Vec3 by = {};
        for (const Mover& mover: movers)
        {
            if (i == (mover.turned ? straight : 0u) + mover.box)
            {
                by = mover.by;
            }
        }
        const Obb   box = boxAt(i);
        const float margin = kMargin + length(fall - by) + turning;
        const auto  m = body.shape.isBox() ? manifold(asBox(body), box, margin) : manifold(asCapsule(body), box, margin);
        if (!m)
        {
            continue;
        }
        // Uma bola rapida que passa ao lado de uma quina nao bate no plano dela.
        if (!body.shape.isBox() && body.shape.half.y <= 0.0f && m->points[0].depth < -kMargin &&
            !collision3d::sweep(Ray{ body.position, fall - by, length(fall - by) * 1.5f }, body.shape.radius + kMargin, box))
        {
            continue;
        }
        keep(*m, i, by * (1.0f / dt));
    }
    if (!solids.terrain.empty())
    {
        std::array<Manifold, 8> many;
        const float             margin = kMargin + length(fall) + turning;
        const int               count = body.shape.isBox() ? manifold(asBox(body), solids.terrain, margin, many.data(), 8)
                                                           : manifold(asCapsule(body), solids.terrain, margin, many.data(), 8);
        for (int i = 0; i < count; ++i)
        {
            keep(many[static_cast<std::size_t>(i)], kGround, {});
        }
    }
}

void World::findTouches(const float dt, const Solids& solids, const std::span<const Mover> movers)
{
    for (const Mover& mover: movers)
    {
        const std::size_t many = mover.turned ? solids.turned.size() : solids.boxes.size();
        if (mover.box < many && dot(mover.by, mover.by) > 0.0f)
        {
            wake(grown(mover.turned ? around(solids.turned[mover.box]) : solids.boxes[mover.box], length(mover.by) + kMargin));
        }
    }

    m_awake.clear();
    for (std::uint32_t i = 0; i < m_slots.size(); ++i)
    {
        if (m_slots[i].used && !m_slots[i].body.asleep)
        {
            m_awake.push_back(i);
        }
    }
    std::swap(m_before, m_touches);
    m_touches.clear();
    if (m_awake.empty())
    {
        std::swap(m_before, m_touches); // ninguem se mexe: os apoios de quem dorme ficam como estao
        return;
    }

    const bool rebuild = m_sinceBuilt >= kRebuild;
    for (const std::uint32_t i: m_awake)
    {
        refit(i, dt);
        if (!rebuild)
        {
            m_index.update(Solids{ m_spaces }, i);
        }
    }
    if (rebuild)
    {
        m_index = collision3d::Index{ Solids{ m_spaces } };
        m_sinceBuilt = 0;
    }
    ++m_sinceBuilt;

    // A lista cresce no meio: quem dormia e foi tocado entra nela, com todos os que dormiam com ele.
    m_done.assign(m_slots.size(), 0);
    for (std::size_t i = 0; i < m_awake.size(); ++i)
    {
        const std::uint32_t a = m_awake[i];
        touchBodies(a, dt);
        touchPlace(a, dt, solids, movers);
        m_done[a] = 1;
    }
}

void World::sleepTogether(const float dt)
{
    // Quem se apoia em quem forma um grupo, e o grupo dorme junto: uma caixa da pilha nao dorme com a de baixo saindo.
    std::vector<std::uint32_t> group(m_slots.size());
    std::iota(group.begin(), group.end(), 0u);
    const auto top = [&](std::uint32_t i) {
        while (group[i] != i)
        {
            i = group[i] = group[group[i]];
        }
        return i;
    };
    for (const Touch& t: m_touches)
    {
        if (t.b != kPlace)
        {
            group[top(t.a)] = top(t.b);
        }
    }
    std::vector<float> quiet(m_slots.size(), kSleepAfter);
    for (const std::uint32_t i: m_awake)
    {
        Slot&       s = m_slots[i];
        const float speed = length(s.body.velocity) + length(s.body.spin) * s.extent;
        // Um tranco de um passo so nao recomeca a conta: uma caixa presa entre outras as vezes treme para sempre.
        s.quiet = speed < kStill ? s.quiet + dt : speed < kTwitch ? std::max(0.0f, s.quiet - 4.0f * dt) : 0.0f;
        float& least = quiet[top(i)];
        least = std::min(least, s.quiet);
    }
    const std::uint32_t first = m_lastIsland + 1;
    for (const std::uint32_t i: m_awake)
    {
        if (const std::uint32_t g = top(i); quiet[g] >= kSleepAfter)
        {
            Slot& s = m_slots[i];
            s.body.asleep = true;
            s.body.velocity = {};
            s.body.spin = {};
            s.island = first + g;
            refit(i, 0.0f);
            m_lastIsland = std::max(m_lastIsland, s.island);
        }
    }
}

void World::step(const float dt, const Solids& solids, const std::span<const Mover> movers)
{
    m_hits.clear();
    if (dt > 0.0f && m_count > 0)
    {
        findTouches(dt, solids, movers);
        if (!m_awake.empty())
        {
            Solver(*this, dt).run();
            sleepTogether(dt);
            // Os apoios de quem ja dormia ficam guardados: ao acordar, a pilha volta inteira, e nao do zero.
            for (const Touch& t: m_before)
            {
                if (m_slots[t.a].body.asleep && !m_done[t.a])
                {
                    m_touches.push_back(t);
                }
            }
            std::ranges::stable_sort(m_touches, {}, &Touch::key);
        }
    }
    m_pushers.clear();
}

} // namespace cengine::physics3d
