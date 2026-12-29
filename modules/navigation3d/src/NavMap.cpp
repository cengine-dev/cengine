#include <cengine/navigation3d/NavMap.hpp>

#include <cengine/collision3d/Contact.hpp>
#include <cengine/collision3d/Walk.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

namespace cengine::navigation3d {
namespace {

using namespace collision3d;
using namespace math3d;

constexpr double kMostCells = 4e6;

/// As oito vizinhas. A oposta de `i` e `i ^ 1`.
constexpr int kAround[8][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { -1, -1 }, { 1, -1 }, { -1, 1 } };

float aside(const Vec3& a, const Vec3& b) { return std::hypot(a.x - b.x, a.z - b.z); }

/// As caixas que um corpo pode tocar a ate `reach` dali. Sem isto, cada pergunta olharia o
/// mundo todo.
void gather(std::vector<Aabb>& near, const std::span<const Aabb> solids, const Vec3& at, const float reach)
{
    near.clear();
    for (const Aabb& box: solids)
    {
        if (at.x > box.min.x - reach && at.x < box.max.x + reach && at.z > box.min.z - reach && at.z < box.max.z + reach)
        {
            near.push_back(box);
        }
    }
}

/// O `walk` nao serve para isto: entalado sob uma laje baixa, ele so nao anda.
bool fits(const Walker& w, const Vec3& feet, const std::span<const Aabb> near)
{
    return std::none_of(near.begin(), near.end(), [&](const Aabb& box) {
        const auto touch = contact(standing(feet, w.height, w.radius), box);
        return touch && touch->depth > w.radius * 0.01f;
    });
}

/// Quem persegue `to` a partir de `from` chega? Mira de novo a cada passo, porque numa fresta se
/// chega escorregando pela parede. Em passos curtos, como os de um jogo: um comprido salta por
/// cima do ponto sem apoio que faz cair.
bool arrives(const Walker& w, const Vec3& from, const Vec3& to, const std::span<const Aabb> near)
{
    const float stride = w.radius * 0.125f;
    const float slack = w.radius * 0.05f; // encostado numa parede, para um fio antes
    const int   patience = 2 * static_cast<int>(std::ceil(aside(from, to) / stride));
    Vec3        at = from;
    for (int i = 0; i < patience && aside(at, to) >= slack; ++i)
    {
        const float left = aside(at, to);
        const Vec3  way = Vec3{ to.x - at.x, 0.0f, to.z - at.z } * (std::min(stride, left) / left);
        const Walk  step = walk(standing(at, w.height, w.radius), way, 1.0f, near, w.stepHeight);
        if (!step.grounded)
        {
            return false;
        }
        at = at + step.displacement;
    }
    // Na quina de um degrau a altura depende de por onde se veio. Mais que um degrau e outro andar.
    return aside(at, to) < slack && std::fabs(at.y - to.y) <= w.stepHeight + slack;
}

/// Os dois na mesma caixa, e nenhuma outra no caminho: passa, e nao e preciso andar. E o caso
/// de quase todo o chao.
bool clear(const Walker& w, const Vec3& a, const Vec3& b, const std::span<const Aabb> near)
{
    const Vec3 low = { std::min(a.x, b.x), a.y, std::min(a.z, b.z) };
    const Vec3 high = { std::max(a.x, b.x), a.y, std::max(a.z, b.z) };
    bool       held = false;
    for (const Aabb& box: near)
    {
        const bool under = box.max.y <= a.y + w.radius * 0.001f;
        held = held || (under && box.max.y >= a.y - w.radius * 0.001f && box.min.x <= low.x && box.max.x >= high.x &&
                        box.min.z <= low.z && box.max.z >= high.z);
        if (!under && box.min.y < a.y + w.height && box.min.x < high.x + w.radius && box.max.x > low.x - w.radius &&
            box.min.z < high.z + w.radius && box.max.z > low.z - w.radius)
        {
            return false;
        }
    }
    return held && std::fabs(a.y - b.y) < w.radius * 0.001f;
}

} // namespace

NavMap::NavMap(const std::span<const Aabb> solids, const Walker& walker, const float cellSize)
    : m_walker(walker), m_cell(cellSize)
{
    if (solids.empty() || !(walker.radius > 0.0f) || !(walker.height > 0.0f) || !(cellSize > 0.0f))
    {
        return;
    }
    Aabb world = solids.front();
    for (const Aabb& box: solids)
    {
        world.min = { std::min(world.min.x, box.min.x), 0.0f, std::min(world.min.z, box.min.z) };
        world.max = { std::max(world.max.x, box.max.x), 0.0f, std::max(world.max.z, box.max.z) };
    }
    // Na beirada do mundo o corpo ainda fica em pe com o centro meio raio para fora.
    const Vec3 out = { walker.radius * 0.5f, 0.0f, walker.radius * 0.5f };
    world = { world.min - out, world.max + out };
    const double columns = std::ceil(static_cast<double>(world.max.x - world.min.x) / cellSize);
    const double rows = std::ceil(static_cast<double>(world.max.z - world.min.z) / cellSize);
    if (!(columns * rows >= 1.0) || !(columns * rows <= kMostCells))
    {
        return;
    }
    m_corner = world.min;
    m_columns = static_cast<int>(columns);
    m_rows = static_cast<int>(rows);

    place(solids);
    link(solids);
    colour();
}

std::size_t NavMap::cell(const int column, const int row) const
{
    return static_cast<std::size_t>(row) * static_cast<std::size_t>(m_columns) + static_cast<std::size_t>(column);
}

void NavMap::place(const std::span<const Aabb> solids)
{
    std::vector<Aabb>  near;
    std::vector<float> tops;
    m_first.reserve(cell(0, m_rows) + 1);
    for (int row = 0; row < m_rows; ++row)
    {
        for (int column = 0; column < m_columns; ++column)
        {
            const std::size_t first = m_spots.size();
            m_first.push_back(static_cast<uint32_t>(first));

            const Vec3 centre = m_corner + Vec3{ (static_cast<float>(column) + 0.5f) * m_cell, 0.0f,
                                                 (static_cast<float>(row) + 0.5f) * m_cell };
            gather(near, solids, centre, m_walker.radius + m_cell);
            tops.clear();
            for (const Aabb& box: near)
            {
                tops.push_back(box.max.y);
            }
            std::sort(tops.begin(), tops.end());
            tops.erase(std::unique(tops.begin(), tops.end()), tops.end());

            for (const float top: tops)
            {
                // Direto no piso. Se nao couber, solto de um degrau acima: ao pe de outro
                // degrau a ponta redonda se apoia na quina dele, e o corpo fica mais alto.
                for (const float lift: { 0.0f, m_walker.stepHeight })
                {
                    const Vec3 from = { centre.x, top + lift, centre.z };
                    const Walk drop = walk(standing(from, m_walker.height, m_walker.radius),
                                           { 0.0f, -lift - m_walker.radius * 0.01f, 0.0f }, 1.0f, near, m_walker.stepHeight);
                    // Empurrado por uma parede, vale onde parou, se ainda e nesta celula: e o que
                    // acha passagens justas que o meio da celula nao acerta.
                    const Vec3  at = from + drop.displacement;
                    const float rise = at.y - top;
                    if (!drop.grounded || rise < -m_walker.radius * 0.05f || rise > m_walker.stepHeight ||
                        std::fabs(at.x - centre.x) > m_cell * 0.5f || std::fabs(at.z - centre.z) > m_cell * 0.5f || !fits(m_walker, at, near))
                    {
                        continue;
                    }
                    // A menos de um degrau e o mesmo lugar: cada vizinha so guarda um.
                    const bool known = std::any_of(m_spots.begin() + static_cast<std::ptrdiff_t>(first), m_spots.end(),
                                                   [&](const Spot& s) { return std::fabs(s.position.y - at.y) <= m_walker.stepHeight; });
                    if (!known)
                    {
                        Spot spot = { .position = at };
                        spot.neighbours.fill(kNone);
                        m_spots.push_back(spot);
                        m_ledge.push_back(std::none_of(near.begin(), near.end(), [&](const Aabb& box) {
                            return box.max.y <= at.y + m_walker.radius * 0.05f && box.max.y >= at.y - m_walker.stepHeight &&
                                   at.x >= box.min.x && at.x <= box.max.x && at.z >= box.min.z && at.z <= box.max.z;
                        }));
                    }
                    break;
                }
            }
        }
    }
    m_first.push_back(static_cast<uint32_t>(m_spots.size()));
}

void NavMap::link(const std::span<const Aabb> solids)
{
    std::vector<Aabb> near;
    for (int row = 0; row < m_rows; ++row)
    {
        for (int column = 0; column < m_columns; ++column)
        {
            const std::size_t here = cell(column, row);
            if (m_first[here] == m_first[here + 1])
            {
                continue;
            }
            // Ate a vizinha da diagonal, e mais o corpo.
            gather(near, solids, m_spots[m_first[here]].position, m_walker.radius + m_cell * 3.0f);
            for (std::size_t way = 0; way < 8; way += 2) // a outra metade e a volta
            {
                const int c = column + kAround[way][0];
                const int r = row + kAround[way][1];
                if (c < 0 || c >= m_columns || r < 0 || r >= m_rows)
                {
                    continue;
                }
                const std::size_t there = cell(c, r);
                for (uint32_t a = m_first[here]; a < m_first[here + 1]; ++a)
                {
                    for (uint32_t b = m_first[there]; b < m_first[there + 1]; ++b)
                    {
                        // So o que se faz nos dois sentidos: pular da beirada nao tem volta.
                        if (m_spots[a].neighbours[way] == kNone && m_spots[b].neighbours[way ^ 1] == kNone &&
                            (clear(m_walker, m_spots[a].position, m_spots[b].position, near) ||
                             (arrives(m_walker, m_spots[a].position, m_spots[b].position, near) &&
                              arrives(m_walker, m_spots[b].position, m_spots[a].position, near))))
                        {
                            m_spots[a].neighbours[way] = b;
                            m_spots[b].neighbours[way ^ 1] = a;
                        }
                    }
                }
            }
        }
    }
}

void NavMap::colour()
{
    std::vector<bool>     seen(m_spots.size(), false);
    std::vector<uint32_t> pending;
    for (uint32_t start = 0; start < m_spots.size(); ++start)
    {
        if (seen[start])
        {
            continue;
        }
        seen[start] = true;
        pending.push_back(start);
        while (!pending.empty())
        {
            Spot& spot = m_spots[pending.back()];
            pending.pop_back();
            spot.island = m_islands;
            for (const uint32_t next: spot.neighbours)
            {
                if (next != kNone && !seen[next])
                {
                    seen[next] = true;
                    pending.push_back(next);
                }
            }
        }
        ++m_islands;
    }
}

int NavMap::columnOf(const uint32_t spot) const
{
    return std::clamp(static_cast<int>((m_spots[spot].position.x - m_corner.x) / m_cell), 0, m_columns - 1);
}

int NavMap::rowOf(const uint32_t spot) const
{
    return std::clamp(static_cast<int>((m_spots[spot].position.z - m_corner.z) / m_cell), 0, m_rows - 1);
}

uint32_t NavMap::nearest(const Vec3& feet) const { return nearestIn(feet, kNone); }

uint32_t NavMap::nearestIn(const Vec3& feet, const uint32_t island) const
{
    const float x = std::floor((feet.x - m_corner.x) / m_cell);
    const float z = std::floor((feet.z - m_corner.z) / m_cell);
    if (m_spots.empty() || !(x >= -1.0f) || !(z >= -1.0f) || !(x <= static_cast<float>(m_columns)) ||
        !(z <= static_cast<float>(m_rows)))
    {
        return kNone;
    }

    uint32_t best = kNone;
    float    least = std::numeric_limits<float>::infinity();
    const int column = static_cast<int>(x);
    const int row = static_cast<int>(z);
    for (int r = std::max(row - 1, 0); r <= std::min(row + 1, m_rows - 1); ++r)
    {
        for (int c = std::max(column - 1, 0); c <= std::min(column + 1, m_columns - 1); ++c)
        {
            for (uint32_t i = m_first[cell(c, r)]; i < m_first[cell(c, r) + 1]; ++i)
            {
                const Vec3  to = m_spots[i].position - feet;
                const float far = to.x * to.x + to.z * to.z; // a altura so separa os andares
                if (std::fabs(to.y) <= m_walker.stepHeight + m_walker.radius * 0.05f && far < least &&
                    (island == kNone || (m_spots[i].island == island && far < m_walker.radius * m_walker.radius &&
                                          std::fabs(to.y) < m_walker.stepHeight * 0.5f)))
                {
                    least = far;
                    best = i;
                }
            }
        }
    }
    return best;
}

} // namespace cengine::navigation3d
