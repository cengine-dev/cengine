#include <cengine/navigation3d/NavMap.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>

namespace cengine::navigation3d {
namespace {

using namespace math3d;

/// Quanto custa a mais passar rente a uma beirada: so por ali se nao houver volta perto.
constexpr float kLedgeCost = 3.0f;

struct Open
{
    float    total;  ///< o que ja andou, e o que falta sem nada no caminho
    uint32_t spot;

    /// No empate, o de numero menor: a mesma pergunta da sempre a mesma resposta.
    bool operator<(const Open& o) const { return total > o.total || (total == o.total && spot > o.spot); }
};

/// O que falta numa grade vazia, que so anda reto ou na diagonal. Em linha reta seria pouco, e a
/// busca abriria muito mais lugares.
float ahead(const Vec3& a, const Vec3& b)
{
    const float x = std::fabs(a.x - b.x);
    const float z = std::fabs(a.z - b.z);
    return std::max(x, z) + 0.41421356f * std::min(x, z);
}

} // namespace

NavMap::Line NavMap::along(const Vec3& feet, const uint32_t from, const Vec3& to, const int lastColumn, const int lastRow) const
{
    // De celula em celula ao longo da reta, e so por onde ha ligacao.
    int       column = columnOf(from);
    int       row = rowOf(from);
    // O corpo pode estar um pouco para fora da celula do lugar dele.
    const auto  within = [&](const float v, const int c, const float corner) {
        return std::clamp(v, corner + static_cast<float>(c) * m_cell, corner + static_cast<float>(c + 1) * m_cell);
    };
    const Vec3  a = { within(feet.x, column, m_corner.x), 0.0f, within(feet.z, row, m_corner.z) };
    const Vec3  way = to - a;
    const int   stepX = way.x > 0.0f ? 1 : -1;
    const int   stepZ = way.z > 0.0f ? 1 : -1;
    const float never = std::numeric_limits<float>::infinity();
    const auto  border = [&](const int c, const int step, const float corner) {
        return corner + static_cast<float>(step > 0 ? c + 1 : c) * m_cell;
    };

    uint32_t at = from;
    for (int left = std::abs(lastColumn - column) + std::abs(lastRow - row); left > 0; --left)
    {
        if (m_ledge[at])
        {
            return { at, false }; // fora do meio da celula, ali o corpo cairia
        }
        const float x = column == lastColumn ? never : (border(column, stepX, m_corner.x) - a.x) / way.x;
        const float z = row == lastRow ? never : (border(row, stepZ, m_corner.z) - a.z) / way.z;
        const bool  alongX = x < z;
        column += alongX ? stepX : 0;
        row += alongX ? 0 : stepZ;
        const std::size_t side = alongX ? (stepX > 0 ? 0 : 1) : (stepZ > 0 ? 2 : 3);
        const uint32_t next = m_spots[at].neighbours[side];
        if ((m_exact[at] >> side & 1u) != 0 || next == kNone)
        {
            return { at, false };
        }
        at = next;
    }
    return { at, true };
}

bool NavMap::sees(const Vec3& feet, const uint32_t from, const uint32_t to) const
{
    const Line line = along(feet, from, m_spots[to].position, columnOf(to), rowOf(to));
    return line.arrived && line.at == to && !m_ledge[to];
}

std::optional<Vec3> NavMap::straight(const Vec3& from, const Vec3& to) const
{
    const uint32_t start = nearest(from);
    if (start == kNone)
    {
        return std::nullopt;
    }
    // Fora da grade tambem serve: a reta para na ultima ligacao. E na divisa de duas celulas a do lugar pode ser a
    // outra: para tras nao se anda.
    const auto cellOf = [this](const float v, const float corner, const int count) {
        return static_cast<int>(std::floor(std::clamp((v - corner) / m_cell, -1.0f, static_cast<float>(count))));
    };
    const int   column = columnOf(start), row = rowOf(start);
    const int   lastColumn = to.x > from.x ? std::max(column, cellOf(to.x, m_corner.x, m_columns)) : std::min(column, cellOf(to.x, m_corner.x, m_columns));
    const int   lastRow = to.z > from.z ? std::max(row, cellOf(to.z, m_corner.z, m_rows)) : std::min(row, cellOf(to.z, m_corner.z, m_rows));
    const Line  line = along(from, start, to, lastColumn, lastRow);
    const Vec3& there = m_spots[line.at].position;
    return line.arrived && !m_ledge[line.at] ? Vec3{ to.x, there.y, to.z } : there;
}

Path NavMap::path(const Vec3& from, const Vec3& to) const
{
    uint32_t start = nearest(from);
    if (start == kNone)
    {
        return {};
    }
    uint32_t goal = nearest(to);
    if (goal != kNone && m_spots[goal].island != m_spots[start].island)
    {
        // Numa quina de degrau o mais perto pode nao ser o lugar em que se esta.
        if (const uint32_t other = nearestIn(from, m_spots[goal].island); other != kNone)
        {
            start = other;
        }
        else if (const uint32_t out = lost(start) ? wayOut(from, m_spots[goal].island) : kNone; out != kNone)
        {
            start = out;
            goal = m_spots[goal].island == m_spots[start].island ? goal : nearestIn(to, m_spots[start].island);
        }
        else
        {
            goal = nearestIn(to, m_spots[start].island);
        }
    }

    const bool reaches = goal != kNone;
    if (!reaches)
    {
        float least = std::numeric_limits<float>::infinity();
        for (uint32_t i = 0; i < m_spots.size(); ++i)
        {
            const Vec3  gap = to - m_spots[i].position;
            const float far = dot(gap, gap);
            if (m_spots[i].island == m_spots[start].island && far < least)
            {
                least = far;
                goal = i;
            }
        }
    }

    const Vec3 end = reaches ? to : m_spots[goal].position;
    if (start == goal || sees(from, start, goal))
    {
        return { { end }, reaches };
    }

    // A*, do fim para o comeco: assim o rastro ja sai na ordem de andar.
    std::vector<float>        walked(m_spots.size(), std::numeric_limits<float>::infinity());
    std::vector<uint32_t>     next(m_spots.size(), kNone);
    std::vector<bool>         done(m_spots.size(), false);
    std::priority_queue<Open> open;
    walked[goal] = 0.0f;
    open.push({ ahead(m_spots[start].position, m_spots[goal].position), goal });
    while (!open.empty())
    {
        const Open now = open.top();
        open.pop();
        if (now.spot == start)
        {
            break;
        }
        const Vec3 here = m_spots[now.spot].position;
        if (done[now.spot])
        {
            continue; // entrou na fila mais de uma vez
        }
        done[now.spot] = true;
        for (const uint32_t other: m_spots[now.spot].neighbours)
        {
            if (other == kNone || done[other])
            {
                continue;
            }
            const Vec3  there = m_spots[other].position;
            const float total = walked[now.spot] + length(there - here) * (m_ledge[other] ? kLedgeCost : 1.0f);
            if (total < walked[other])
            {
                walked[other] = total;
                next[other] = now.spot;
                open.push({ total + ahead(m_spots[start].position, there), other });
            }
        }
    }

    // Parte da vizinha que da o menor caminho contando de onde o corpo esta mesmo. Partindo
    // sempre da mais perto, ele iria e viria entre duas que mandam uma para a outra.
    const Vec3 body = from;
    const auto whole = [&](const uint32_t i) { return walked[i] + length(m_spots[i].position - body); };
    uint32_t   first = start;
    for (const uint32_t other: m_spots[start].neighbours)
    {
        if (other != kNone && whole(other) < whole(first))
        {
            first = other;
        }
    }

    // Esticado como um fio: de cada ponto, o mais longe que se ve.
    std::vector<uint32_t> trail;
    if (first != start)
    {
        trail.push_back(start); // e dali que ele olha, porque ainda nao chegou a outra
    }
    // Fora do centro da celula, o que se ve do centro pode estar tapado: antes, vai ate ele.
    const Vec3 off = { m_spots[start].position.x - from.x, 0.0f, m_spots[start].position.z - from.z };
    const bool centred = length(off) < m_walker.radius * 0.1f;
    for (uint32_t i = first; i != kNone; i = next[i])
    {
        trail.push_back(i);
    }
    Path found = { {}, reaches };
    if (trail.size() == 1)
    {
        return { { end }, reaches };
    }
    for (std::size_t i = 0; i + 1 < trail.size();)
    {
        std::size_t far = i + 1;
        for (std::size_t j = i + 2; j < trail.size() && (j - far) <= 8; ++j) // passada a quina, volta a ver
        {
            if (sees(i == 0 ? from : m_spots[trail[i]].position, trail[i], trail[j]))
            {
                far = j;
            }
        }
        if (i == 0 && far == 1 && first == start && !centred && !sees(from, start, trail[1]))
        {
            found.points.push_back(m_spots[start].position);
        }
        i = far;
        found.points.push_back(m_spots[trail[i]].position);
    }
    found.points.back() = end;
    return found;
}

} // namespace cengine::navigation3d
