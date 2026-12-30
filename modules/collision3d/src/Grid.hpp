#pragma once

#include <cengine/collision3d/Shapes.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

// Interno: as casas e os triangulos de um `Terrain`.

namespace cengine::collision3d {

inline constexpr float kInfinity = std::numeric_limits<float>::infinity();

/// `from + speed * t`, tambem com `t` infinito.
inline float along(const float from, const float speed, const float t) { return speed == 0.0f ? from : from + speed * t; }

struct Span
{
    float from;
    float to;
};

/// O trecho em que `at + speed * t` esta entre `low` e `high`. Vazio quando `from > to`.
inline Span within(const float at, const float speed, const float low, const float high, const Span& s)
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

} // namespace cengine::collision3d
