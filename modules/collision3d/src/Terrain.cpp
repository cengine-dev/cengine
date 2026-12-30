#include <cengine/collision3d/Terrain.hpp>

#include <cengine/collision3d/Contact.hpp>
#include <cengine/collision3d/Sweep.hpp>

#include "Nearest.hpp"
#include "Segments.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <utility>

// As tres perguntas contra o terreno. Nenhuma olha a grade inteira: cada uma anda so pelas casas
// que o raio, a esfera ou o corpo alcanca.

namespace cengine::collision3d {
namespace {

using namespace math3d;

constexpr float kInfinity = std::numeric_limits<float>::infinity();

/// `from + speed * t`, tambem com `t` infinito.
float along(const float from, const float speed, const float t) { return speed == 0.0f ? from : from + speed * t; }

struct Span
{
    float from;
    float to;
};

/// O trecho em que `at + speed * t` esta entre `low` e `high`. Vazio quando `from > to`.
Span within(const float at, const float speed, const float low, const float high, const Span& s)
{
    if (speed == 0.0f)
    {
        return at >= low && at <= high ? s : Span{ 1.0f, 0.0f };
    }
    const float a = (low - at) / speed;
    const float b = (high - at) / speed;
    return { std::max(s.from, std::min(a, b)), std::min(s.to, std::max(a, b)) };
}

/// Um dos dois triangulos de uma casa. `a`, `b`, `c` no mundo, e a normal para cima.
struct Triangle
{
    Vec3 a, b, c;
    Vec3 normal;

    Triangle(const Vec3& p, const Vec3& q, const Vec3& r) : a(p), b(q), c(r), normal(normalized(cross(q - p, r - p))) {}

    [[nodiscard]] float above(const Vec3& p) const { return dot(p - a, normal); }
    [[nodiscard]] float top() const { return std::max({ a.y, b.y, c.y }); }

    /// Este lugar, visto de cima, esta no triangulo?
    [[nodiscard]] bool covers(const Vec3& p) const
    {
        const auto side = [&](const Vec3& from, const Vec3& to) {
            return (to.z - from.z) * (p.x - from.x) - (to.x - from.x) * (p.z - from.z) >= 0.0f;
        };
        return side(a, b) && side(b, c) && side(c, a);
    }
};

class Grid
{
public:
    explicit Grid(const Terrain& t) : m_t(t) {}

    [[nodiscard]] int lastColumn() const { return m_t.columns - 2; }
    [[nodiscard]] int lastRow() const { return m_t.rows - 2; }

    /// Em casas, a partir do canto.
    [[nodiscard]] float column(const float x) const { return (x - m_t.origin.x) / m_t.cell; }
    [[nodiscard]] float row(const float z) const { return (z - m_t.origin.z) / m_t.cell; }

    [[nodiscard]] static int cellOf(const float at, const int last)
    {
        return static_cast<int>(std::clamp(std::floor(at), 0.0f, static_cast<float>(last)));
    }

    [[nodiscard]] Vec3 point(const int i, const int j) const
    {
        const auto at = static_cast<std::size_t>(j) * static_cast<std::size_t>(m_t.columns) + static_cast<std::size_t>(i);
        return m_t.origin + Vec3{ static_cast<float>(i) * m_t.cell, m_t.heights[at], static_cast<float>(j) * m_t.cell };
    }

    /// O de `u >= v`, com `u` ao longo de X e `v` ao longo de Z dentro da casa, ou o outro.
    [[nodiscard]] Triangle triangle(const int i, const int j, const bool nearX) const
    {
        const Vec3 a = point(i, j);
        const Vec3 c = point(i + 1, j + 1);
        return nearX ? Triangle(a, c, point(i + 1, j)) : Triangle(a, point(i, j + 1), c);
    }

    [[nodiscard]] Triangle under(const float column, const float row) const
    {
        const int i = cellOf(column, lastColumn());
        const int j = cellOf(row, lastRow());
        return triangle(i, j, column - static_cast<float>(i) >= row - static_cast<float>(j));
    }

    [[nodiscard]] std::optional<float> height(const Vec3& p) const
    {
        const float c = column(p.x);
        const float r = row(p.z);
        if (!(c >= 0.0f && r >= 0.0f && c <= static_cast<float>(lastColumn() + 1) && r <= static_cast<float>(lastRow() + 1)))
        {
            return std::nullopt;
        }
        const Triangle t = under(c, r);
        return t.a.y - ((p.x - t.a.x) * t.normal.x + (p.z - t.a.z) * t.normal.z) / t.normal.y;
    }

    /// As casas de um retangulo do mundo. Vazio quando ele esta todo fora.
    struct Cells
    {
        int i0, i1, j0, j1;
    };
    [[nodiscard]] Cells cells(const float minX, const float maxX, const float minZ, const float maxZ) const
    {
        if (!(column(maxX) >= 0.0f && row(maxZ) >= 0.0f && column(minX) <= static_cast<float>(lastColumn() + 1) &&
              row(minZ) <= static_cast<float>(lastRow() + 1)))
        {
            return { 0, -1, 0, -1 };
        }
        return { cellOf(column(minX), lastColumn()), cellOf(column(maxX), lastColumn()), cellOf(row(minZ), lastRow()),
                 cellOf(row(maxZ), lastRow()) };
    }

private:
    const Terrain& m_t;
};

/// As arestas de uma casa, cada uma uma vez so: as de tras sao da casa vizinha, a nao ser na ultima
/// que se vai olhar.
template <class Look>
void edgesOf(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const bool lastColumn, const bool lastRow, const Look& look)
{
    look(a, b);
    look(d, a);
    look(a, c);
    if (lastColumn)
    {
        look(b, c);
    }
    if (lastRow)
    {
        look(c, d);
    }
}

/// O ponto mais fundo do eixo da capsula, no pedaco dele que esta sobre o triangulo. Negativo
/// e embaixo dele, medido na vertical.
float lowestOver(const Capsule& capsule, const Triangle& t)
{
    const Vec3 dir = capsule.b - capsule.a;
    float      from = 0.0f;
    float      to = 1.0f;
    for (const auto& [p, q]: { std::pair{ t.a, t.b }, std::pair{ t.b, t.c }, std::pair{ t.c, t.a } })
    {
        const float at = (q.z - p.z) * (capsule.a.x - p.x) - (q.x - p.x) * (capsule.a.z - p.z);
        const float speed = (q.z - p.z) * dir.x - (q.x - p.x) * dir.z;
        const Span  s = within(at, speed, 0.0f, kInfinity, { from, to });
        from = s.from;
        to = s.to;
    }
    if (!(from <= to))
    {
        return kInfinity;
    }
    return std::min(t.above(capsule.a + dir * from), t.above(capsule.a + dir * to)) / t.normal.y;
}

} // namespace

std::optional<float> heightAt(const Terrain& terrain, const float x, const float z)
{
    return terrain.empty() ? std::nullopt : Grid(terrain).height({ x, 0.0f, z });
}

std::optional<RayHit> raycast(const Ray& ray, const Terrain& terrain)
{
    const Vec3 dir = normalized(ray.direction);
    if (terrain.empty() || dot(dir, dir) == 0.0f || !(ray.maxDistance >= 0.0f))
    {
        return std::nullopt;
    }
    const Grid grid(terrain);
    const auto here = grid.height(ray.origin);
    if (here && ray.origin.y <= *here)
    {
        return RayHit{ 0.0f, ray.origin, -dir };
    }
    const auto hitAt = [&](const float t, const Vec3& normal) -> std::optional<RayHit> {
        return t <= ray.maxDistance ? std::optional(RayHit{ t, ray.origin + dir * t, normal }) : std::nullopt;
    };

    const float column = grid.column(ray.origin.x);
    const float row = grid.row(ray.origin.z);
    const float acrossX = dir.x / terrain.cell;
    const float acrossZ = dir.z / terrain.cell;
    if (acrossX == 0.0f && acrossZ == 0.0f)
    {
        return here && dir.y < 0.0f ? hitAt(ray.origin.y - *here, grid.under(column, row).normal) : std::nullopt;
    }

    Span s = within(column, acrossX, 0.0f, static_cast<float>(grid.lastColumn() + 1), { 0.0f, ray.maxDistance });
    s = within(row, acrossZ, 0.0f, static_cast<float>(grid.lastRow() + 1), s);
    if (!(s.from <= s.to))
    {
        return std::nullopt;
    }

    // Visto de cima, o raio troca de triangulo ao cruzar uma linha de X inteiro, de Z inteiro, ou
    // um corte, em que `X - Z` e inteiro. De uma a outra o chao e um plano so.
    struct Lines
    {
        float at, speed, next;

        Lines(const float start, const float v, const float t) : at(start), speed(v)
        {
            const float now = along(at, speed, t);
            next = speed > 0.0f ? std::floor(now) + 1.0f : std::ceil(now) - 1.0f;
        }
        [[nodiscard]] float time() const { return speed == 0.0f ? kInfinity : (next - at) / speed; }
        void                step() { next += speed > 0.0f ? 1.0f : -1.0f; }
    };
    std::array<Lines, 3> lines = { Lines(column, acrossX, s.from), Lines(row, acrossZ, s.from),
                                   Lines(column - row, acrossX - acrossZ, s.from) };

    // Quem entra pela beirada ja embaixo do chao nao o acerta por baixo. E e o `above`, e nao cada
    // triangulo, que lembra de que lado se estava: na emenda nao ha por onde escapar.
    bool above = here.has_value();
    bool first = true;
    for (float t = s.from; t < s.to || first;)
    {
        Lines&         crossed = *std::ranges::min_element(lines, {}, &Lines::time);
        const float    end = std::min(std::max(crossed.time(), t), s.to);
        const float    middle = t + (end - t) * 0.5f;
        const Triangle ground = grid.under(column + acrossX * middle, row + acrossZ * middle);
        const float    before = ground.above(ray.origin + dir * t);
        const float    after = ground.above(ray.origin + dir * end);
        above = above || (first && before > 0.0f);
        const float speed = dot(dir, ground.normal);
        if (above && speed < 0.0f && (before <= 0.0f || after <= 0.0f))
        {
            return hitAt(before <= 0.0f ? t : std::clamp(t - before / speed, t, end), ground.normal);
        }
        above = above || after > 0.0f;
        first = false;
        if (end >= s.to)
        {
            break;
        }
        t = end;
        crossed.step();
    }
    return std::nullopt;
}

std::optional<RayHit> sweep(const Ray& path, const float radius, const Terrain& terrain)
{
    if (radius <= 0.0f)
    {
        return raycast(path, terrain);
    }
    const Vec3 dir = normalized(path.direction);
    if (terrain.empty() || dot(dir, dir) == 0.0f || !(path.maxDistance >= 0.0f))
    {
        return std::nullopt;
    }
    if (contact(Capsule{ path.origin, path.origin, radius }, terrain))
    {
        return RayHit{ 0.0f, path.origin, -dir };
    }

    const Grid            grid(terrain);
    const Vec3&           o = path.origin;
    const bool            fromOutside = !grid.height(o);
    std::optional<RayHit> nearest;
    Ray                   left = { o, dir, path.maxDistance };
    const auto            keep = [&](const std::optional<RayHit>& hit) {
        if (hit && (!nearest || hit->distance < nearest->distance))
        {
            // Quem vem de fora pode estar saindo do chao por baixo. Ai ele ja esta dentro, e este
            // nao e o primeiro toque.
            const Vec3 center = o + dir * hit->distance;
            if (!fromOutside || !contact(Capsule{ center, center, radius * 0.99f }, terrain))
            {
                nearest = hit;
                left.maxDistance = hit->distance;
            }
        }
    };
    const auto [i0, i1, j0, j1] = [&] {
        const auto reach = [&](const float at, const float speed) {
            const float end = along(at, speed, path.maxDistance);
            return Span{ std::min(at, end) - radius, std::max(at, end) + radius };
        };
        const Span x = reach(o.x, dir.x);
        const Span z = reach(o.z, dir.z);
        return grid.cells(x.from, x.to, z.from, z.to);
    }();
    const auto cell = [&, i1 = i1, j1 = j1](const int i, const int j) {
        const Vec3 a = grid.point(i, j);
        const Vec3 b = grid.point(i + 1, j);
        const Vec3 c = grid.point(i + 1, j + 1);
        const Vec3 d = grid.point(i, j + 1);
        Span       s = within(o.x, dir.x, a.x - radius, c.x + radius, { 0.0f, left.maxDistance });
        s = within(o.z, dir.z, a.z - radius, c.z + radius, s);
        const float y0 = along(o.y, dir.y, s.from);
        const float y1 = along(o.y, dir.y, s.to);
        if (!(s.from <= s.to) || std::min(y0, y1) - radius > std::max({ a.y, b.y, c.y, d.y }) ||
            std::max(y0, y1) + radius < std::min({ a.y, b.y, c.y, d.y }))
        {
            return;
        }
        for (const Triangle& t: { Triangle(a, c, b), Triangle(a, d, c) })
        {
            const float speed = dot(dir, t.normal);
            const float time = speed < 0.0f ? (radius - t.above(o)) / speed : -1.0f;
            const Vec3  touch = o + dir * time - t.normal * radius;
            if (time >= 0.0f && time <= left.maxDistance && t.covers(touch))
            {
                keep(RayHit{ time, touch, t.normal });
            }
        }
        edgesOf(a, b, c, d, i == i1, j == j1, [&](const Vec3& p, const Vec3& q) { keep(sweep(left, radius, Capsule{ p, q, 0.0f })); });
    };

    // Linha a linha da grade, na ordem em que a esfera passa por elas: o que ja se achou encurta o
    // resto do caminho.
    for (int n = 0; n <= j1 - j0; ++n)
    {
        const int  j = dir.z >= 0.0f ? j0 + n : j1 - n;
        const Span s = within(o.z, dir.z, grid.point(0, j).z - radius, grid.point(0, j + 1).z + radius, { 0.0f, left.maxDistance });
        if (!(s.from <= s.to))
        {
            continue;
        }
        const float x0 = along(o.x, dir.x, s.from);
        const float x1 = along(o.x, dir.x, s.to);
        const int   from = std::max(i0, Grid::cellOf(grid.column(std::min(x0, x1) - radius), grid.lastColumn()));
        const int   to = std::min(i1, Grid::cellOf(grid.column(std::max(x0, x1) + radius), grid.lastColumn()));
        for (int m = 0; m <= to - from; ++m)
        {
            cell(dir.x >= 0.0f ? from + m : to - m, j);
        }
    }
    return nearest;
}

std::optional<Contact> contact(const Capsule& capsule, const Terrain& terrain)
{
    if (terrain.empty())
    {
        return std::nullopt;
    }
    const Grid  grid(terrain);
    const float r = capsule.radius;
    const float low = std::min(capsule.a.y, capsule.b.y);
    const auto  [i0, i1, j0, j1] = grid.cells(std::min(capsule.a.x, capsule.b.x) - r, std::max(capsule.a.x, capsule.b.x) + r,
                                              std::min(capsule.a.z, capsule.b.z) - r, std::max(capsule.a.z, capsule.b.z) + r);

    float nearest2 = kInfinity;
    Vec3  onAxis = {};
    Vec3  onGround = {};
    float lift = 0.0f;
    bool  under = false;
    const auto keep = [&](const Vec3& p, const Vec3& q) {
        const float d2 = dot(p - q, p - q);
        if (d2 < nearest2)
        {
            nearest2 = d2;
            onAxis = p;
            onGround = q;
        }
    };
    for (int j = j0; j <= j1; ++j)
    {
        for (int i = i0; i <= i1; ++i)
        {
            const Vec3 a = grid.point(i, j);
            const Vec3 b = grid.point(i + 1, j);
            const Vec3 c = grid.point(i + 1, j + 1);
            const Vec3 d = grid.point(i, j + 1);
            if (low - r > std::max({ a.y, b.y, c.y, d.y }))
            {
                continue;
            }
            for (const Triangle& t: { Triangle(a, c, b), Triangle(a, d, c) })
            {
                under = under || lowestOver(capsule, t) <= 0.0f;
                const float gap = std::min(t.above(capsule.a), t.above(capsule.b));
                lift = std::max(lift, std::min((r - gap) / t.normal.y, t.top() + r - low));
                for (const Vec3& end: { capsule.a, capsule.b })
                {
                    const Vec3 foot = end - t.normal * t.above(end);
                    if (t.covers(foot))
                    {
                        keep(end, foot);
                    }
                }
            }
            edgesOf(a, b, c, d, i == i1, j == j1, [&](const Vec3& p, const Vec3& q) {
                Vec3 s;
                Vec3 g;
                closestPoints(capsule.a, capsule.b, p, q, s, g);
                keep(s, g);
            });
        }
    }
    if (under)
    {
        return Contact{ { 0.0f, 1.0f, 0.0f }, lift };
    }
    return nearest2 < kInfinity ? betweenPoints(onAxis, onGround, r, { 0.0f, 1.0f, 0.0f }) : std::nullopt;
}

} // namespace cengine::collision3d
