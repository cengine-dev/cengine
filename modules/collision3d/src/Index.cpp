#include <cengine/collision3d/Index.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

namespace cengine::collision3d {
namespace {

using namespace math3d;

constexpr std::uint32_t kInLeaf = 4;
constexpr std::uint32_t kNobody = 0xffffffffu;

Vec3 least(const Vec3& a, const Vec3& b) { return { std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z) }; }
Vec3 most(const Vec3& a, const Vec3& b) { return { std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z) }; }

/// Com uma folga que cresce com a distancia da origem: longe dela, a conta arredonda mais.
Aabb loose(const Aabb& box)
{
    const Vec3  far = most(-box.min, box.max);
    const float pad = 1e-4f + 2e-6f * std::max({ std::fabs(far.x), std::fabs(far.y), std::fabs(far.z) });
    return { box.min - Vec3{ pad, pad, pad }, box.max + Vec3{ pad, pad, pad } };
}

Aabb spotOf(const Solids& solids, const std::size_t which)
{
    return loose(which < solids.boxes.size() ? solids.boxes[which] : around(solids.turned[which - solids.boxes.size()]));
}

} // namespace

Aabb around(const Obb& box)
{
    const Vec3 x = rotate(box.rotation, { box.half.x, 0.0f, 0.0f });
    const Vec3 y = rotate(box.rotation, { 0.0f, box.half.y, 0.0f });
    const Vec3 z = rotate(box.rotation, { 0.0f, 0.0f, box.half.z });
    const Vec3 half = { std::fabs(x.x) + std::fabs(y.x) + std::fabs(z.x), std::fabs(x.y) + std::fabs(y.y) + std::fabs(z.y),
                        std::fabs(x.z) + std::fabs(y.z) + std::fabs(z.z) };
    return { box.center - half, box.center + half };
}

Index::Index(const Solids& solids) : m_straight(solids.boxes.size())
{
    const auto count = static_cast<std::uint32_t>(solids.boxes.size() + solids.turned.size());
    if (count == 0)
    {
        return;
    }
    m_spots.reserve(count);
    m_items.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i)
    {
        m_spots.push_back(spotOf(solids, i));
        m_items.push_back(i);
    }
    m_leaves.resize(count);
    m_nodes.push_back({});
    m_parents.push_back(kNobody);
    split(0, 0, count);
}

void Index::split(const std::uint32_t node, const std::uint32_t first, const std::uint32_t count)
{
    if (count <= kInLeaf)
    {
        m_nodes[node].first = first;
        m_nodes[node].count = count;
        for (std::uint32_t i = first; i < first + count; ++i)
        {
            m_leaves[m_items[i]] = node;
        }
        fit(node);
        return;
    }

    // Metade para cada lado, no eixo em que os centros mais se espalham.
    const auto middle = [this](const std::uint32_t item) { return m_spots[item].min + m_spots[item].max; };
    Vec3       low = middle(m_items[first]);
    Vec3       high = low;
    for (std::uint32_t i = first + 1; i < first + count; ++i)
    {
        low = least(low, middle(m_items[i]));
        high = most(high, middle(m_items[i]));
    }
    const Vec3  wide = high - low;
    const auto  along = [&](const Vec3& v) { return wide.x >= wide.y && wide.x >= wide.z ? v.x : wide.z >= wide.y ? v.z : v.y; };
    const auto  from = m_items.begin() + first;
    const auto  half = count / 2;
    std::nth_element(from, from + half, from + count, [&](const std::uint32_t a, const std::uint32_t b) {
        const float left = along(middle(a));
        const float right = along(middle(b));
        return left != right ? left < right : a < b; // o empate nao pode depender do compilador
    });

    const auto children = static_cast<std::uint32_t>(m_nodes.size());
    m_nodes[node].first = children;
    m_nodes.resize(children + 2);
    m_parents.resize(children + 2, node);
    split(children, first, half);
    split(children + 1, first + half, count - half);
    fit(node);
}

void Index::fit(const std::uint32_t node)
{
    Node&      n = m_nodes[node];
    const auto join = [&n](const Aabb& box) { n.bounds = { least(n.bounds.min, box.min), most(n.bounds.max, box.max) }; };
    if (n.count > 0)
    {
        n.bounds = m_spots[m_items[n.first]];
        for (std::uint32_t i = n.first + 1; i < n.first + n.count; ++i)
        {
            join(m_spots[m_items[i]]);
        }
        return;
    }
    n.bounds = m_nodes[n.first].bounds;
    join(m_nodes[n.first + 1].bounds);
}

void Index::update(const Solids& solids, const std::size_t which, const bool turned)
{
    const std::size_t item = which + (turned ? solids.boxes.size() : 0);
    if (!fits(solids) || item >= m_spots.size())
    {
        return;
    }
    m_spots[item] = spotOf(solids, item);
    for (std::uint32_t node = m_leaves[item]; node != kNobody; node = m_parents[node])
    {
        fit(node);
    }
}

void Index::collect(const Aabb& area, std::vector<std::uint32_t>& found) const
{
    const auto touches = [&area](const Aabb& box) {
        return area.max.x >= box.min.x && area.min.x <= box.max.x && area.max.z >= box.min.z && area.min.z <= box.max.z &&
               area.max.y >= box.min.y && area.min.y <= box.max.y;
    };
    const auto    begin = static_cast<std::ptrdiff_t>(found.size());
    std::uint32_t stack[64];
    std::size_t   waiting = 0;
    if (!m_nodes.empty())
    {
        stack[waiting++] = 0;
    }
    while (waiting > 0)
    {
        const Node& node = m_nodes[stack[--waiting]];
        if (!touches(node.bounds))
        {
            continue;
        }
        if (node.count == 0)
        {
            stack[waiting++] = node.first;
            stack[waiting++] = node.first + 1;
            continue;
        }
        for (std::uint32_t i = node.first; i < node.first + node.count; ++i)
        {
            if (touches(m_spots[m_items[i]]))
            {
                found.push_back(m_items[i]);
            }
        }
    }
    std::sort(found.begin() + begin, found.end());
}

} // namespace cengine::collision3d
