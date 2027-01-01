#include <cengine/collision3d/Manifold.hpp>

#include <cengine/collision3d/Contact.hpp>

#include "Grid.hpp"
#include "Segments.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace cengine::collision3d {
namespace {

using namespace math3d;

/// Uma caixa com os eixos ja calculados: sao lidos dezenas de vezes.
struct Box
{
    Vec3                 center;
    std::array<Vec3, 3>  axis;
    std::array<float, 3> half;

    explicit Box(const Obb& b)
        : center(b.center), axis{ rotate(b.rotation, { 1.0f, 0.0f, 0.0f }), rotate(b.rotation, { 0.0f, 1.0f, 0.0f }),
                                  rotate(b.rotation, { 0.0f, 0.0f, 1.0f }) },
          half{ b.half.x, b.half.y, b.half.z }
    {
    }

    /// Quanto ela vai do centro para um lado.
    [[nodiscard]] float reach(const Vec3& d) const
    {
        return half[0] * std::fabs(dot(axis[0], d)) + half[1] * std::fabs(dot(axis[1], d)) + half[2] * std::fabs(dot(axis[2], d));
    }
};

/// O que separa as duas ao longo de `normal`, que aponta de `b` para `a`. Negativo: entraram uma na outra.
float gap(const Box& a, const Box& b, const Vec3& normal) { return dot(a.center - b.center, normal) - a.reach(normal) - b.reach(normal); }

/// Ate quatro cantos de uma face, cortados pelos lados de outra: no maximo oito.
struct Polygon
{
    std::array<Vec3, 12> at;
    int                  count = 0;

    void add(const Vec3& p)
    {
        if (count < static_cast<int>(at.size()))
        {
            at[static_cast<std::size_t>(count++)] = p;
        }
    }

    /// Fica so o que tem `dot(p, n) <= limit`.
    void cut(const Vec3& n, const float limit)
    {
        const Polygon old = *this;
        count = 0;
        for (int i = 0; i < old.count; ++i)
        {
            const Vec3& p = old.at[static_cast<std::size_t>(i)];
            const Vec3& q = old.at[static_cast<std::size_t>((i + 1) % old.count)];
            const float dp = dot(p, n) - limit;
            const float dq = dot(q, n) - limit;
            if (dp <= 0.0f)
            {
                add(p);
            }
            if ((dp < 0.0f && dq > 0.0f) || (dp > 0.0f && dq < 0.0f))
            {
                add(p + (q - p) * (dp / (dp - dq)));
            }
        }
    }
};

/// Quatro de muitos: o mais fundo, o mais longe dele, e os que abrem mais o apoio para cada lado. Menos que isso a
/// caixa manca, e mais so custa.
void keepFour(Manifold& m, const std::array<Manifold::Point, 12>& all, const int count)
{
    if (count <= 4)
    {
        std::copy_n(all.begin(), count, m.points.begin());
        m.count = count;
        return;
    }
    const auto pick = [&](const auto& score) {
        int   best = 0;
        float most = -kInfinity;
        for (int i = 0; i < count; ++i)
        {
            if (const float s = score(all[static_cast<std::size_t>(i)]); s > most)
            {
                most = s;
                best = i;
            }
        }
        return all[static_cast<std::size_t>(best)];
    };
    const auto a = pick([](const Manifold::Point& p) { return p.depth; });
    const auto b = pick([&](const Manifold::Point& p) { return dot(p.at - a.at, p.at - a.at); });
    const auto side = [&](const Manifold::Point& p) { return dot(cross(b.at - a.at, p.at - a.at), m.normal); };
    m.points = { a, b, pick(side), pick([&](const Manifold::Point& p) { return -side(p); }) };
    m.count = 4;
}

/// O eixo `which` de `flat` e o da face em que `other` se apoia. `normal` sai de `flat`.
void faceContact(Manifold& m, const Box& flat, const std::size_t which, const Vec3& normal, const Box& other, const float margin)
{
    // A face de `other` mais de frente para a outra.
    std::size_t facing = 0;
    float       most = -1.0f;
    for (std::size_t i = 0; i < 3; ++i)
    {
        if (const float f = std::fabs(dot(other.axis[i], normal)); f > most)
        {
            most = f;
            facing = i;
        }
    }
    const float sign = dot(other.axis[facing], normal) > 0.0f ? -1.0f : 1.0f;
    const Vec3  middle = other.center + other.axis[facing] * (sign * other.half[facing]);
    const Vec3  u = other.axis[(facing + 1) % 3] * other.half[(facing + 1) % 3];
    const Vec3  v = other.axis[(facing + 2) % 3] * other.half[(facing + 2) % 3];
    Polygon     face;
    for (const Vec3& p: { middle + u + v, middle - u + v, middle - u - v, middle + u - v })
    {
        face.add(p);
    }
    for (const std::size_t i: { (which + 1) % 3, (which + 2) % 3 })
    {
        const float at = dot(flat.center, flat.axis[i]);
        face.cut(flat.axis[i], at + flat.half[i]);
        face.cut(-flat.axis[i], -at + flat.half[i]);
    }

    const float                      top = dot(flat.center, normal) + flat.half[which];
    std::array<Manifold::Point, 12>  all;
    int                              count = 0;
    for (int i = 0; i < face.count; ++i)
    {
        const Vec3& p = face.at[static_cast<std::size_t>(i)];
        const float depth = top - dot(p, normal);
        if (depth >= -margin)
        {
            all[static_cast<std::size_t>(count++)] = { p + normal * (depth * 0.5f), depth };
        }
    }
    keepFour(m, all, count);
}

/// A aresta de `b`, ao longo do eixo `i`, mais para o lado de `d`.
std::pair<Vec3, Vec3> edgeToward(const Box& b, const std::size_t i, const Vec3& d)
{
    Vec3 middle = b.center;
    for (const std::size_t k: { (i + 1) % 3, (i + 2) % 3 })
    {
        middle = middle + b.axis[k] * (dot(b.axis[k], d) > 0.0f ? b.half[k] : -b.half[k]);
    }
    return { middle - b.axis[i] * b.half[i], middle + b.axis[i] * b.half[i] };
}

void addRound(Manifold& m, const std::optional<Contact>& c, const Vec3& center, const float radius, const float margin)
{
    if (c && m.count < 4)
    {
        const float depth = c->depth - margin; // a capsula foi perguntada com a margem no raio
        m.normal = c->normal;
        m.points[static_cast<std::size_t>(m.count++)] = { center - c->normal * (radius - depth * 0.5f), depth };
    }
}

} // namespace

std::optional<Manifold> manifold(const Obb& first, const Obb& second, const float margin)
{
    const Box  a(first);
    const Box  b(second);
    const Vec3 between = a.center - b.center;

    // Quinze direcoes podem separar duas caixas. A que mais separa, ou menos entra, e a do contato. Uma so que passe
    // da margem, e elas nao se tocam.
    float       faceGap = -kInfinity;
    bool        ofA = false;
    std::size_t which = 0;
    Vec3        normal;
    for (std::size_t i = 0; i < 6; ++i)
    {
        const Vec3& axis = i < 3 ? b.axis[i] : a.axis[i - 3];
        const Vec3  n = dot(between, axis) < 0.0f ? -axis : axis;
        const float g = gap(a, b, n);
        if (g > margin)
        {
            return std::nullopt;
        }
        // A troca pede uma folga: sem ela, quase empatadas, elas se revezariam a cada passo, e a pilha tremeria.
        if (g > faceGap + (i == 0 ? 0.0f : 0.0005f))
        {
            faceGap = g;
            ofA = i >= 3;
            which = i % 3;
            normal = n;
        }
    }
    float       edgeGap = -kInfinity;
    std::size_t edgeA = 0;
    std::size_t edgeB = 0;
    Vec3        edgeNormal;
    for (std::size_t i = 0; i < 3; ++i)
    {
        for (std::size_t j = 0; j < 3; ++j)
        {
            const Vec3  c = cross(a.axis[i], b.axis[j]);
            const float size = length(c);
            if (size < 0.02f)
            {
                continue; // quase paralelas: as faces ja responderam
            }
            const Vec3  n = c * ((dot(between, c) < 0.0f ? -1.0f : 1.0f) / size);
            const float g = gap(a, b, n);
            if (g > margin)
            {
                return std::nullopt;
            }
            if (g > edgeGap)
            {
                edgeGap = g;
                edgeA = i;
                edgeB = j;
                edgeNormal = n;
            }
        }
    }

    Manifold m;
    // Uma face segura em quatro pontos, e uma aresta em um: na duvida, a face.
    if (edgeGap > faceGap + 0.002f)
    {
        const auto [p1, q1] = edgeToward(a, edgeA, -edgeNormal);
        const auto [p2, q2] = edgeToward(b, edgeB, edgeNormal);
        Vec3 onA;
        Vec3 onB;
        closestPoints(p1, q1, p2, q2, onA, onB);
        m.normal = edgeNormal;
        m.points[0] = { (onA + onB) * 0.5f, -edgeGap };
        m.count = 1;
        return m;
    }

    m.normal = normal;
    if (ofA)
    {
        faceContact(m, a, which, -normal, b, margin);
        m.normal = normal;
    }
    else
    {
        faceContact(m, b, which, normal, a, margin);
    }
    return m.count > 0 ? std::optional(m) : std::nullopt;
}

std::optional<Manifold> manifold(const Capsule& a, const Obb& b, const float margin)
{
    const Capsule fat = { a.a, a.b, a.radius + margin };
    const auto    worst = contact(fat, b);
    if (!worst)
    {
        return std::nullopt;
    }
    Manifold m;
    const Vec3 axis = a.b - a.a;
    if (dot(axis, axis) < kTiny)
    {
        addRound(m, worst, a.a, a.radius, margin);
        return m;
    }
    // Deitada, ela se apoia nas duas pontas. As pontas so contam se empurram para o mesmo lado que o pior ponto.
    for (const Vec3& end: { a.a, a.b })
    {
        if (const auto c = contact(Capsule{ end, end, fat.radius }, b); c && dot(c->normal, worst->normal) > 0.95f)
        {
            addRound(m, c, end, a.radius, margin);
        }
    }
    m.normal = worst->normal;
    const float deepest = m.count == 0 ? -kInfinity : std::max(m.points[0].depth, m.count > 1 ? m.points[1].depth : -kInfinity);
    if (worst->depth - margin > deepest + 0.002f)
    {
        // Encosta no meio: atravessada numa quina. O ponto do eixo mais perto da caixa, por tentativa: a distancia ao
        // longo dele so desce e depois so sobe.
        float low = 0.0f;
        float high = 1.0f;
        const auto depthAt = [&](const float t) {
            const Vec3 p = a.a + axis * t;
            const auto c = contact(Capsule{ p, p, fat.radius }, b);
            return c ? c->depth : -length(p - b.center);
        };
        for (int i = 0; i < 20; ++i)
        {
            const float l = low + (high - low) * 0.382f;
            const float h = low + (high - low) * 0.618f;
            (depthAt(l) > depthAt(h) ? high : low) = depthAt(l) > depthAt(h) ? h : l;
        }
        m.count = std::min(m.count, 3);
        addRound(m, worst, a.a + axis * ((low + high) * 0.5f), a.radius, margin);
    }
    return m;
}

std::optional<Manifold> manifold(const Capsule& a, const Capsule& b, const float margin)
{
    const auto worst = contact(Capsule{ a.a, a.b, a.radius + margin }, b);
    if (!worst)
    {
        return std::nullopt;
    }
    Manifold   m;
    const auto add = [&](const Vec3& p, const Vec3& q) {
        const float depth = a.radius + b.radius - dot(p - q, worst->normal);
        if (depth >= -margin && m.count < 4)
        {
            m.points[static_cast<std::size_t>(m.count++)] = { q + worst->normal * (b.radius - depth * 0.5f), depth };
        }
    };
    m.normal = worst->normal;
    const Vec3  along = a.b - a.a;
    const Vec3  other = b.b - b.a;
    const Vec3  both = cross(along, other);
    const float a2 = dot(along, along);
    const float b2 = dot(other, other);
    if (a2 > kTiny && b2 > kTiny && dot(both, both) < 0.0025f * a2 * b2)
    {
        // Quase paralelas: apoiam-se ao longo do trecho em que estao lado a lado, e nao num ponto.
        const float s = dot(b.a - a.a, along) / a2;
        const float t = dot(b.b - a.a, along) / a2;
        const float from = std::max(0.0f, std::min(s, t));
        const float to = std::min(1.0f, std::max(s, t));
        if (to - from > 0.05f)
        {
            for (const float at: { from, to })
            {
                const Vec3 p = a.a + along * at;
                add(p, b.a + other * std::clamp(dot(p - b.a, other) / b2, 0.0f, 1.0f));
            }
            if (m.count > 0)
            {
                return m;
            }
        }
    }
    Vec3 p;
    Vec3 q;
    closestPoints(a.a, a.b, b.a, b.b, p, q);
    m.points[0] = { q + worst->normal * (b.radius - (worst->depth - margin) * 0.5f), worst->depth - margin };
    m.count = 1;
    return m;
}

int manifold(const Obb& a, const Terrain& b, const float margin, Manifold* const out, const int most)
{
    if (b.empty() || most <= 0)
    {
        return 0;
    }
    const Grid grid(b);
    const Box  box(a);
    int        count = 0;
    const auto add = [&](const Vec3& normal, const Vec3& at, const float depth) {
        Manifold m;
        m.normal = normal;
        m.points[0] = { at, depth };
        m.count = 1;
        if (count < most)
        {
            out[count++] = m;
            return;
        }
        // Cheio: sai o mais raso.
        Manifold* const least = std::min_element(out, out + count, [](const Manifold& x, const Manifold& y) { return x.points[0].depth < y.points[0].depth; });
        if (least->points[0].depth < depth)
        {
            *least = m;
        }
    };
    for (int i = 0; i < 8; ++i)
    {
        const Vec3 corner = box.center + box.axis[0] * (i & 1 ? box.half[0] : -box.half[0]) + box.axis[1] * (i & 2 ? box.half[1] : -box.half[1]) +
                            box.axis[2] * (i & 4 ? box.half[2] : -box.half[2]);
        if (grid.height(corner))
        {
            const Triangle t = grid.under(grid.column(corner.x), grid.row(corner.z));
            if (const float above = t.above(corner); above <= margin)
            {
                add(t.normal, corner - t.normal * (above * 0.5f), -above);
            }
        }
    }
    const Aabb        around3 = around(a);
    const Grid::Cells cells = grid.cells(around3.min.x, around3.max.x, around3.min.z, around3.max.z);
    for (int j = cells.j0; j <= cells.j1 + 1; ++j)
    {
        for (int i = cells.i0; i <= cells.i1 + 1; ++i)
        {
            const Vec3  p = grid.point(i, j);
            const Vec3  d = p - box.center;
            float       best = kInfinity;
            Vec3        down;
            bool        inside = true;
            for (std::size_t k = 0; k < 3 && inside; ++k)
            {
                const float at = dot(d, box.axis[k]);
                inside = std::fabs(at) < box.half[k] + margin;
                // So as faces que olham para baixo: por ali o pico entrou.
                const float sign = box.axis[k].y > 0.0f ? -1.0f : 1.0f;
                if (const float depth = box.half[k] - sign * at; std::fabs(box.axis[k].y) > 0.3f && depth < best)
                {
                    best = depth;
                    down = box.axis[k] * sign;
                }
            }
            if (inside && best < kInfinity)
            {
                add(-down, p + down * (best * 0.5f), best);
            }
        }
    }
    return count;
}

int manifold(const Capsule& a, const Terrain& b, const float margin, Manifold* const out, const int most)
{
    int        count = 0;
    const Vec3 axis = a.b - a.a;
    const bool ball = dot(axis, axis) < kTiny;
    // As pontas e o meio: numa crista, uma capsula deitada se apoia no meio dela.
    for (const float t: { 0.0f, 1.0f, 0.5f })
    {
        const Vec3 p = a.a + axis * t;
        if (const auto c = contact(Capsule{ p, p, a.radius + margin }, b); c && count < most && !(ball && t > 0.0f))
        {
            addRound(out[count] = Manifold{}, c, p, a.radius, margin);
            ++count;
        }
    }
    return count;
}

} // namespace cengine::collision3d
