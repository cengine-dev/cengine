#include "Footing.hpp"

#include "Grid.hpp"
#include "Segments.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace cengine::collision3d {
namespace {

using namespace math3d;

/// De um ponto da grade a outro, em colunas e linhas.
using Step = std::array<int, 2>;

/// O terreno em volta de um corpo: cada face, cada ponto e cada aresta, uma vez so.
///
/// Quem toca num ponto ou numa aresta so toca **de verdade** se nada do que chega ali passar do
/// plano do toque. Senao quem barra, ou segura, e a face vizinha. Sem essa regra tropeca-se na
/// emenda de dois triangulos, e fica-se de pe no meio de uma encosta ingreme.
class Around
{
public:
    Around(const Terrain& terrain, const float x, const float z, const float reach)
        : m_t(terrain), m_grid(terrain), m_cells(m_grid.cells(x - reach, x + reach, z - reach, z + reach))
    {
    }

    /// `face(Triangle)`, `corner(ponto, real)` e `edge(de, ate, real)`, em que `real(n)` diz se um
    /// toque ali com a normal `n` e de verdade. Se `face` diz falso para todas, nenhuma se alcanca, e
    /// acaba ali.
    template <class Face, class Corner, class Edge>
    void visit(const Face& face, const Corner& corner, const Edge& edge) const
    {
        const auto [i0, i1, j0, j1] = m_cells;
        bool any = false;
        for (int j = j0; j <= j1; ++j)
        {
            for (int i = i0; i <= i1; ++i)
            {
                any |= face(m_grid.triangle(i, j, true));
                any |= face(m_grid.triangle(i, j, false));
            }
        }
        if (!any)
        {
            return;
        }
        constexpr std::array<Step, 6> kLinked = { { { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 0 }, { -1, -1 }, { 0, -1 } } };
        // Para onde cada aresta vai, e as outras pontas dos dois triangulos dela.
        constexpr std::array<std::array<Step, 3>, 3> kEdges = { { { { { 1, 0 }, { 1, 1 }, { 0, -1 } } },
                                                                 { { { 0, 1 }, { 1, 1 }, { -1, 0 } } },
                                                                 { { { 1, 1 }, { 1, 0 }, { 0, 1 } } } } };
        for (int j = j0; j <= j1 + 1 && i0 <= i1; ++j)
        {
            for (int i = i0; i <= i1 + 1; ++i)
            {
                const Vec3 p = m_grid.point(i, j);
                const auto below = [&, i = i, j = j](const Vec3& n, const Step& to) {
                    return !exists(i + to[0], j + to[1]) || dot(n, m_grid.point(i + to[0], j + to[1]) - p) <= 1e-3f * m_t.cell;
                };
                corner(p, [&](const Vec3& n) { return std::ranges::all_of(kLinked, [&](const Step& to) { return below(n, to); }); });
                for (const auto& [to, one, other]: kEdges)
                {
                    if (exists(i + to[0], j + to[1]))
                    {
                        edge(p, m_grid.point(i + to[0], j + to[1]), [&, &one = one, &other = other](const Vec3& n) {
                            return below(n, one) && below(n, other);
                        });
                    }
                }
            }
        }
    }

private:
    [[nodiscard]] bool exists(const int i, const int j) const { return i >= 0 && j >= 0 && i < m_t.columns && j < m_t.rows; }

    const Terrain& m_t;
    Grid           m_grid;
    Grid::Cells    m_cells;
};

} // namespace

std::optional<float> restingFeet(const Terrain& terrain, const float x, const float z, const float radius, const float upright,
                                 const float lowest, const float highest)
{
    std::optional<float> best;
    const auto           keep = [&](const float center) {
        const float feet = center - radius;
        if (feet >= lowest && feet <= highest && (!best || feet > *best))
        {
            best = feet;
        }
    };
    const auto face = [&](const Triangle& t) {
        const Vec3 touch = { x - t.normal.x * radius, 0.0f, z - t.normal.z * radius };
        if (t.normal.y >= upright && t.covers(touch))
        {
            keep(t.a.y - ((touch.x - t.a.x) * t.normal.x + (touch.z - t.a.z) * t.normal.z) / t.normal.y + t.normal.y * radius);
        }
        return true;
    };
    const auto corner = [&](const Vec3& p, const auto& real) {
        const float dx = x - p.x;
        const float dz = z - p.z;
        const float up2 = radius * radius - dx * dx - dz * dz;
        if (up2 < upright * upright * radius * radius)
        {
            return;
        }
        const float up = std::sqrt(up2);
        if (real(Vec3{ dx, up, dz } * (1.0f / radius)))
        {
            keep(p.y + up);
        }
    };
    const auto edge = [&](const Vec3& p, const Vec3& q, const auto& real) {
        const float dx = x - p.x;
        const float dz = z - p.z;
        const float ex = q.x - p.x;
        const float ez = q.z - p.z;
        const float off = dx * ez - dz * ex;
        if (off * off > radius * radius * (ex * ex + ez * ez))
        {
            return; // vista de cima, a reta passa longe
        }
        const float size = length(q - p);
        const Vec3  e = (q - p) * (1.0f / size);
        // A que altura sobre `p` o centro encosta na reta: `flat * y^2 - 2 * half * y + ... = 0`.
        const float k = dx * e.x + dz * e.z;
        const float flat = 1.0f - e.y * e.y;
        const float half = e.y * k;
        const float inside = half * half - flat * (dx * dx + dz * dz - k * k - radius * radius);
        if (inside < 0.0f)
        {
            return;
        }
        const float y = (half + std::sqrt(inside)) / flat;
        const float s = k + e.y * y;
        const Vec3  n = (Vec3{ dx, y, dz } - e * s) * (1.0f / radius);
        if (s >= 0.0f && s <= size && n.y >= upright && real(n))
        {
            keep(p.y + y);
        }
    };
    Around(terrain, x, z, radius).visit(face, corner, edge);
    return best;
}

std::optional<Contact> steepest(const Terrain& terrain, const Capsule& body, const float upright, const float skin,
                                const bool floorsToo)
{
    const float            r = body.radius;
    const Vec3&            foot = body.a.y <= body.b.y ? body.a : body.b;
    const float            head = std::max(body.a.y, body.b.y);
    std::optional<Contact> worst;
    const auto             matters = [&](const float up, const float depth) {
        return (!worst || depth > worst->depth) && (up < upright || (floorsToo && depth > skin));
    };
    const auto face = [&](const Triangle& t) {
        const float above = t.above(foot); // o resto do corpo esta mais longe ainda
        if (above > 0.0f && above <= r && matters(t.normal.y, r - above) && t.covers(foot - t.normal * above))
        {
            worst = Contact{ t.normal, r - above };
        }
        return above <= r;
    };
    const auto touch = [&](const Vec3& onAxis, const Vec3& onGround, const auto& real) {
        const Vec3  d = onAxis - onGround;
        const float d2 = dot(d, d);
        if (d2 > r * r || d2 <= kTiny * kTiny)
        {
            return;
        }
        const float far = std::sqrt(d2);
        const Vec3  n = d * (1.0f / far);
        if (matters(n.y, r - far) && real(n))
        {
            worst = Contact{ n, r - far };
        }
    };
    const auto corner = [&](const Vec3& p, const auto& real) { touch({ foot.x, std::clamp(p.y, foot.y, head), foot.z }, p, real); };
    const auto edge = [&](const Vec3& p, const Vec3& q, const auto& real) {
        const float ex = q.x - p.x;
        const float ez = q.z - p.z;
        const float off = (foot.x - p.x) * ez - (foot.z - p.z) * ex;
        if (std::max(p.y, q.y) < foot.y - r || off * off > r * r * (ex * ex + ez * ez))
        {
            return;
        }
        Vec3 s;
        Vec3 g;
        closestPoints(body.a, body.b, p, q, s, g);
        // So a ponta mesmo: um pouco para dentro da aresta o ponto ja nao se diz de verdade, e ninguem
        // responderia.
        const float end2 = 1e-10f * dot(q - p, q - p);
        if (dot(g - p, g - p) > end2 && dot(g - q, g - q) > end2) // nas pontas, quem responde e o ponto
        {
            touch(s, g, real);
        }
    };
    Around(terrain, foot.x, foot.z, r).visit(face, corner, edge);
    return worst;
}

} // namespace cengine::collision3d
