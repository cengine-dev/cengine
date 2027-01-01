#include "Solver.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace cengine::physics3d {
namespace {

using namespace math3d;

constexpr float kSlop = 0.002f;      // quanto pode ficar dentro: sem isso o apoio pisca, e a pilha treme
constexpr float kPushOut = 3.0f;     // m/s: o mais depressa que se tira alguem de dentro de outro
constexpr float kMaxSpeed = 100.0f;  // m/s
constexpr float kMaxSpin = 60.0f;    // rad/s
constexpr float kAlmostStill = 0.15f; // m/s
constexpr float kCalm = 3.0f;         // por segundo
constexpr float kBounceFrom = 1.0f;  // m/s: abaixo disso nada quica, ou nunca pararia

Vec3 limited(const Vec3& v, const float most)
{
    const float l = length(v);
    return l > most ? v * (most / l) : v;
}

} // namespace

World::Solver::Solver(World& world, const float dt) : m_world(world), m_dt(dt)
{
    prepare();
    prepareShoves();
}

void World::Solver::run()
{
    const int   substeps = std::max(1, m_world.m_settings.substeps);
    const float h = m_dt / static_cast<float>(substeps);
    // Uma mola de 30 vezes por segundo, ou menos se os pedacos forem longos, e que nao balanca.
    const float omega = 2.0f * std::numbers::pi_v<float> * std::min(30.0f, 0.25f / h);
    const float a1 = 2.0f * 10.0f + h * omega;
    const float a2 = h * omega * a1;
    m_spring = { omega / a1, a2 / (1.0f + a2), 1.0f / (1.0f + a2) };

    for (int i = 0; i < substeps; ++i)
    {
        for (Moving& m: m_moving)
        {
            if (m.inverseMass > 0.0f)
            {
                const Slot& s = m_world.m_slots[m.slot];
                const float calm = length(m.velocity) + length(m.spin) * s.extent < kAlmostStill ? m.calm : 0.0f;
                m.velocity = limited((m.velocity + m_world.m_settings.gravity * h) * (1.0f / (1.0f + h * (s.damping + calm))), kMaxSpeed);
                m.spin = limited(m.spin * (1.0f / (1.0f + h * (s.spinDamping + calm))), kMaxSpin);
            }
        }
        for (Link& l: m_links) // o que segurou no pedaco anterior quase sempre segura neste
        {
            for (int p = 0; p < l.touch->count; ++p)
            {
                const auto     at = static_cast<std::size_t>(p);
                const Support& s = l.supports[at];
                const Point&   point = l.touch->points[at];
                const Vec3     impulse = l.touch->normal * point.normalImpulse + point.friction;
                l.a->hit(impulse, s.armA);
                l.b->hit(-impulse, s.armB);
            }
            l.a->spin = l.a->spin + l.a->resist(l.touch->rolling);
            l.b->spin = l.b->spin - l.b->resist(l.touch->rolling);
        }
        push(h);
        solve(h, true);
        m_elapsed += h;
        for (Moving& m: m_moving)
        {
            m.moved = m.moved + m.velocity * h;
            const Vec3 half = m.spin * (0.5f * h);
            m.turned = Quat{ half.x, half.y, half.z, 1.0f } * m.turned; // o produto ja volta com tamanho 1
        }
        solve(h, false);
    }
    bounceBack();
    finish();
}

void World::Solver::prepare()
{
    // O primeiro e o lugar: tudo zero, e nada o move.
    std::vector<std::uint32_t> where(m_world.m_slots.size(), 0);
    m_moving.reserve(m_world.m_awake.size() + 1);
    m_moving.emplace_back();
    for (const std::uint32_t i: m_world.m_awake)
    {
        const Slot& s = m_world.m_slots[i];
        Moving      m;
        m.slot = i;
        m.velocity = s.body.velocity;
        m.spin = s.body.spin;
        m.inverseMass = s.inverseMass;
        const Vec3 x = rotate(s.body.rotation, { 1.0f, 0.0f, 0.0f });
        const Vec3 y = rotate(s.body.rotation, { 0.0f, 1.0f, 0.0f });
        const Vec3 z = rotate(s.body.rotation, { 0.0f, 0.0f, 1.0f });
        const Vec3 k = s.inverseInertia;
        m.ix = x * (k.x * x.x) + y * (k.y * y.x) + z * (k.z * z.x);
        m.iy = x * (k.x * x.y) + y * (k.y * y.y) + z * (k.z * z.y);
        m.iz = x * (k.x * x.z) + y * (k.y * y.z) + z * (k.z * z.z);
        where[i] = static_cast<std::uint32_t>(m_moving.size());
        m_moving.push_back(m);
    }

    // Uma pilha alta balanca milimetros por muito tempo, e nunca dormiria. Quem esta apoiado e quase parado freia mais.
    for (const Touch& t: m_world.m_touches)
    {
        for (const std::uint32_t i: { t.a, t.b })
        {
            if (i != kPlace)
            {
                m_moving[where[i]].calm = kCalm;
            }
        }
    }

    m_links.reserve(m_world.m_touches.size());
    for (Touch& t: m_world.m_touches)
    {
        const bool  onPlace = t.b == kPlace;
        const Slot& a = m_world.m_slots[t.a];
        const Slot* b = onPlace ? nullptr : &m_world.m_slots[t.b];
        Link        l;
        l.touch = &t;
        l.a = &m_moving[where[t.a]];
        l.b = &m_moving[onPlace ? 0 : where[t.b]];
        l.friction = std::sqrt(a.friction * (b ? b->friction : m_world.m_settings.friction));
        l.bounce = std::max(a.bounce, b ? b->bounce : m_world.m_settings.bounce);
        l.rolling = std::max(a.rolling * a.body.shape.radius, b ? b->rolling * b->body.shape.radius : 0.0f);
        const Vec3& n = t.normal;
        for (int p = 0; p < t.count; ++p)
        {
            const Point& point = t.points[static_cast<std::size_t>(p)];
            Support&     s = l.supports[static_cast<std::size_t>(p)];
            s.armA = point.at - a.body.position;
            s.armB = b ? point.at - b->body.position : Vec3{};
            s.gap = -point.depth;
            s.approach = dot(l.a->speedAt(s.armA) - l.b->speedAt(s.armB) - t.groundVelocity, n);
            const auto along = [&](const Vec3& d) {
                const Vec3 ca = cross(s.armA, d);
                const Vec3 cb = cross(s.armB, d);
                return l.a->inverseMass + l.b->inverseMass + dot(ca, l.a->resist(ca)) + dot(cb, l.b->resist(cb));
            };
            s.massNormal = 1.0f / along(n);
            // O atrito usa uma massa so para o plano inteiro, a do lado em que ele e mais dificil de segurar.
            const Vec3 u = normalized(std::fabs(n.y) < 0.9f ? cross(n, { 0.0f, 1.0f, 0.0f }) : cross(n, { 1.0f, 0.0f, 0.0f }));
            s.massFriction = 1.0f / std::max(along(u), along(cross(n, u)));
        }
        if (l.rolling > 0.0f)
        {
            const auto ease = [](const Moving& m) { return std::max({ m.ix.x, m.iy.y, m.iz.z }); };
            l.massRolling = 1.0f / (ease(*l.a) + ease(*l.b));
        }
        m_links.push_back(l);
    }
    // O que nao se mexe por ultimo, porque o ultimo e quem manda: um corpo espremido por um elevador entra nele, e nao no
    // chao.
    std::ranges::stable_partition(m_links, [](const Link& l) { return l.touch->b != kPlace || dot(l.touch->groundVelocity, l.touch->groundVelocity) > 0.0f; });
}

void World::Solver::prepareShoves()
{
    for (const Pusher& who: m_world.m_pushers)
    {
        for (std::size_t i = 1; i < m_moving.size(); ++i)
        {
            Moving&     m = m_moving[i];
            const Body& body = m_world.m_slots[m.slot].body;
            const float margin = 0.03f + length(who.velocity) * m_dt;
            const Vec3  between = body.position - (who.who.a + who.who.b) * 0.5f;
            const float reach = m_world.m_slots[m.slot].extent + who.who.radius + length(who.who.b - who.who.a) * 0.5f + margin;
            if (dot(between, between) > reach * reach)
            {
                continue;
            }
            const Vec3 up = rotate(body.rotation, { 0.0f, body.shape.half.y, 0.0f });
            const auto c = body.shape.isBox() ? manifold(who.who, Obb{ body.position, body.shape.half, body.rotation }, margin)
                                              : manifold(who.who, Capsule{ body.position - up, body.position + up, body.shape.radius }, margin);
            if (!c)
            {
                continue;
            }
            Shove s;
            s.body = &m;
            s.normal = -c->normal; // de quem empurra para o corpo
            s.wanted = dot(who.velocity, s.normal);
            if (s.wanted <= 0.0f)
            {
                continue;
            }
            Vec3 at = {};
            for (int p = 0; p < c->count; ++p)
            {
                at = at + c->points[static_cast<std::size_t>(p)].at * (1.0f / static_cast<float>(c->count));
            }
            s.arm = at - body.position;
            const Vec3 turn = cross(s.arm, s.normal);
            s.mass = 1.0f / (m.inverseMass + dot(turn, m.resist(turn)));
            s.most = who.strength;
            m_shoves.push_back(s);
        }
    }
}

void World::Solver::push(const float h)
{
    for (Shove& s: m_shoves)
    {
        const float amount = std::clamp((s.wanted - dot(s.body->speedAt(s.arm), s.normal)) * s.mass, 0.0f, s.most * h);
        s.body->hit(s.normal * amount, s.arm);
    }
}

void World::Solver::solve(const float h, const bool spring)
{
    for (Link& l: m_links)
    {
        Moving&     a = *l.a;
        Moving&     b = *l.b;
        Touch&      t = *l.touch;
        const Vec3& n = t.normal;
        float       total = 0.0f;
        for (int p = 0; p < t.count; ++p)
        {
            Support&    s = l.supports[static_cast<std::size_t>(p)];
            Point&      point = t.points[static_cast<std::size_t>(p)];
            const Vec3  apart = a.moved + rotate(a.turned, s.armA) - s.armA - b.moved - rotate(b.turned, s.armB) + s.armB - t.groundVelocity * m_elapsed;
            const float gap = s.gap + dot(apart, n);
            float       bias = 0.0f;
            float       mass = 1.0f;
            float       loose = 0.0f;
            if (gap > 0.0f)
            {
                bias = gap / h; // ainda nao encosta: pode chegar ate la, e nao passar
            }
            else if (spring && gap < -kSlop)
            {
                bias = std::max(m_spring.rate * (gap + kSlop), -kPushOut);
                mass = m_spring.mass;
                loose = m_spring.impulse;
            }
            const float speed = dot(a.speedAt(s.armA) - b.speedAt(s.armB) - t.groundVelocity, n);
            const float before = point.normalImpulse;
            point.normalImpulse = std::max(0.0f, before - s.massNormal * mass * (speed + bias) - loose * before);
            s.most = std::max(s.most, point.normalImpulse);
            total += point.normalImpulse;
            const Vec3 impulse = n * (point.normalImpulse - before);
            a.hit(impulse, s.armA);
            b.hit(-impulse, s.armB);
        }
        for (int p = 0; p < t.count; ++p)
        {
            const Support& s = l.supports[static_cast<std::size_t>(p)];
            Point&         point = t.points[static_cast<std::size_t>(p)];
            const Vec3     speed = a.speedAt(s.armA) - b.speedAt(s.armB) - t.groundVelocity;
            const Vec3     slide = speed - n * dot(speed, n);
            const Vec3     before = point.friction;
            point.friction = limited(before - slide * s.massFriction, l.friction * point.normalImpulse);
            const Vec3 impulse = point.friction - before;
            a.hit(impulse, s.armA);
            b.hit(-impulse, s.armB);
        }
        if (l.rolling > 0.0f)
        {
            const Vec3 before = t.rolling;
            t.rolling = limited(before - (a.spin - b.spin) * l.massRolling, l.rolling * total);
            a.spin = a.spin + a.resist(t.rolling - before);
            b.spin = b.spin - b.resist(t.rolling - before);
        }
    }
}

void World::Solver::bounceBack()
{
    for (Link& l: m_links)
    {
        for (int p = 0; l.bounce > 0.0f && p < l.touch->count; ++p)
        {
            Support& s = l.supports[static_cast<std::size_t>(p)];
            Point&   point = l.touch->points[static_cast<std::size_t>(p)];
            if (s.approach > -kBounceFrom || s.most == 0.0f)
            {
                continue;
            }
            const float speed = dot(l.a->speedAt(s.armA) - l.b->speedAt(s.armB) - l.touch->groundVelocity, l.touch->normal);
            const float before = point.normalImpulse;
            point.normalImpulse = std::max(0.0f, before - s.massNormal * (speed + l.bounce * s.approach));
            const Vec3 impulse = l.touch->normal * (point.normalImpulse - before);
            l.a->hit(impulse, s.armA);
            l.b->hit(-impulse, s.armB);
        }
    }
}

void World::Solver::finish()
{
    for (const Link& l: m_links)
    {
        const Touch& t = *l.touch;
        float        fastest = 0.0f;
        std::size_t  where = 0;
        for (int p = 0; p < t.count; ++p)
        {
            const Support& s = l.supports[static_cast<std::size_t>(p)];
            if (s.most > 0.0f && -s.approach > fastest)
            {
                fastest = -s.approach;
                where = static_cast<std::size_t>(p);
            }
        }
        if (t.fresh && fastest >= m_world.m_settings.hitSpeed)
        {
            m_world.m_hits.push_back({ m_world.idOf(t.a), t.b == kPlace ? std::nullopt : std::optional(m_world.idOf(t.b)), t.points[where].at,
                                       t.normal, fastest });
        }
    }
    for (std::size_t i = 1; i < m_moving.size(); ++i)
    {
        const Moving& m = m_moving[i];
        Body&         body = m_world.m_slots[m.slot].body;
        body.velocity = m.velocity;
        body.spin = m.spin;
        body.position = body.position + m.moved;
        body.rotation = m.turned * body.rotation;
    }
}

} // namespace cengine::physics3d
