#include <cengine/navigation3d/NavMap.hpp>

#include "InParallel.hpp"

#include <cengine/collision3d/Contact.hpp>
#include <cengine/collision3d/Index.hpp>
#include <cengine/collision3d/Sweep.hpp>
#include <cengine/collision3d/Terrain.hpp>
#include <cengine/collision3d/Walk.hpp>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <limits>
#include <optional>
#include <utility>

namespace cengine::navigation3d {
namespace {

using namespace collision3d;
using namespace math3d;

constexpr double kMostCells = 4e6;

/// Com menos celulas que isto, chamar ajuda demora mais que fazer.
constexpr int kWorthSharing = 2000;

/// As oito vizinhas. A oposta de `i` e `i ^ 1`.
constexpr int kAround[8][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { -1, -1 }, { 1, -1 }, { -1, 1 } };

float aside(const Vec3& a, const Vec3& b) { return std::hypot(a.x - b.x, a.z - b.z); }

/// Todo o lugar que o terreno ocupa, visto de cima.
Aabb around(const Terrain& t)
{
    const Vec3 size = { static_cast<float>(t.columns - 1) * t.cell, 0.0f, static_cast<float>(t.rows - 1) * t.cell };
    return { t.origin, t.origin + size };
}

/// Em que casas do terreno se anda em qualquer direcao.
class Gentle
{
public:
    Gentle(const Terrain& terrain, const float maxSlope) : m_t(terrain)
    {
        if (terrain.empty())
        {
            return;
        }
        // Um triangulo sobe `along` num lado da casa e `across` no outro.
        const float limit = std::tan(std::min(maxSlope, 1.4f)) * terrain.cell;
        const auto  walkable = [&](const float along, const float across) { return along * along + across * across <= limit * limit; };
        m_gentle.reserve(terrain.heights.size());
        for (int j = 0; j + 1 < terrain.rows; ++j)
        {
            for (int i = 0; i + 1 < terrain.columns; ++i)
            {
                const auto  at = static_cast<std::size_t>(j) * static_cast<std::size_t>(terrain.columns) + static_cast<std::size_t>(i);
                const float a = terrain.heights[at];
                const float b = terrain.heights[at + 1];
                const float d = terrain.heights[at + static_cast<std::size_t>(terrain.columns)];
                const float c = terrain.heights[at + static_cast<std::size_t>(terrain.columns) + 1];
                m_gentle.push_back(walkable(b - a, c - b) && walkable(c - d, d - a));
            }
        }
    }

    /// Este retangulo esta todo no terreno, e so em casas assim? Entao um corpo dentro dele passa.
    [[nodiscard]] bool covers(const float minX, const float minZ, const float maxX, const float maxZ) const
    {
        if (m_gentle.empty())
        {
            return false;
        }
        const float i0 = std::floor((minX - m_t.origin.x) / m_t.cell);
        const float j0 = std::floor((minZ - m_t.origin.z) / m_t.cell);
        const float i1 = std::floor((maxX - m_t.origin.x) / m_t.cell);
        const float j1 = std::floor((maxZ - m_t.origin.z) / m_t.cell);
        if (i0 < 0.0f || j0 < 0.0f || i1 > static_cast<float>(m_t.columns - 2) || j1 > static_cast<float>(m_t.rows - 2))
        {
            return false;
        }
        for (int j = static_cast<int>(j0); j <= static_cast<int>(j1); ++j)
        {
            for (int i = static_cast<int>(i0); i <= static_cast<int>(i1); ++i)
            {
                if (!m_gentle[static_cast<std::size_t>(j) * static_cast<std::size_t>(m_t.columns - 1) + static_cast<std::size_t>(i)])
                {
                    return false;
                }
            }
        }
        return true;
    }

private:
    Terrain              m_t;
    std::vector<uint8_t> m_gentle;
};

/// O que um corpo pode tocar perto de um ponto. Sem isto, cada pergunta olharia o mundo todo.
class Near
{
public:
    Near(const Solids& world, const Walker& w) : gentle(world.terrain, w.maxSlope), m_world(world), m_index(world)
    {
        for (const Obb& box: world.turned)
        {
            m_worldBounds.push_back(around(box));
        }
        if (!world.terrain.empty())
        {
            m_buried = world.terrain.origin.y + *std::ranges::min_element(world.terrain.heights) - w.stepHeight - w.radius;
        }
    }

    void gather(const Vec3& at, const float reach) { gather(Aabb{ at, at }, reach); }

    void gather(const Aabb& at, const float reach)
    {
        const auto close = [&](const Aabb& box) {
            return at.max.x > box.min.x - reach && at.min.x < box.max.x + reach && at.max.z > box.min.z - reach &&
                   at.min.z < box.max.z + reach;
        };
        // Um bloco todo debaixo do terreno ninguem alcanca, e ele tiraria o atalho do terreno aberto.
        const Aabb hills = around(m_world.terrain);
        const bool covered = !m_world.terrain.empty() && at.min.x - reach >= hills.min.x && at.max.x + reach <= hills.max.x &&
                             at.min.z - reach >= hills.min.z && at.max.z + reach <= hills.max.z;
        const auto matters = [&](const Aabb& box) { return close(box) && !(covered && box.max.y < m_buried); };
        boxes.clear();
        turned.clear();
        bounds.clear();
        constexpr float kFar = std::numeric_limits<float>::infinity();
        m_found.clear();
        m_index.collect({ { at.min.x - reach, -kFar, at.min.z - reach }, { at.max.x + reach, kFar, at.max.z + reach } }, m_found);
        for (const uint32_t which: m_found)
        {
            if (which < m_world.boxes.size())
            {
                if (matters(m_world.boxes[which]))
                {
                    boxes.push_back(m_world.boxes[which]);
                }
            }
            else if (const std::size_t i = which - m_world.boxes.size(); matters(m_worldBounds[i]))
            {
                turned.push_back(m_world.turned[i]);
                bounds.push_back(m_worldBounds[i]);
            }
        }
        terrain = !m_world.terrain.empty() && close(around(m_world.terrain)) ? m_world.terrain : Terrain{};
    }

    [[nodiscard]] Solids solids() const { return { boxes, turned, terrain }; }

    /// Ha chao inclinado por perto?
    [[nodiscard]] bool hilly() const { return !turned.empty() || !terrain.empty(); }

    std::vector<Aabb> boxes;
    std::vector<Obb>  turned;
    std::vector<Aabb> bounds; ///< em volta de cada um de `turned`
    Terrain           terrain;
    Gentle            gentle; ///< do mundo todo

private:
    Solids                m_world;
    Index                 m_index;
    std::vector<uint32_t> m_found;
    std::vector<Aabb>     m_worldBounds;
    float                 m_buried = 0.0f; ///< o que acaba abaixo disto, no terreno, esta enterrado
};

/// Quanto uma rampa sobe por metro, no maximo. Zero se nao pode haver uma.
float climbOf(const Walker& w, const Solids& solids)
{
    return solids.turned.empty() && solids.terrain.empty() ? 0.0f : std::tan(std::min(w.maxSlope, 1.4f));
}

/// O `walk` com as medidas do corpo.
Walk go(const Walker& w, const Vec3& feet, const Vec3& by, const Near& near)
{
    return walk(standing(feet, w.height, w.radius), by, 1.0f, near.solids(), w.stepHeight, w.maxSlope);
}

/// Onde os pes assentam, a ate meio raio abaixo dali. Entre duas faces ingremes do terreno quem segura o
/// corpo sao as duas, e so o peso o encosta nelas: em passos curtos, como os de um jogo, porque uma
/// queda comprida para no ultimo passo livre.
std::optional<Vec3> settled(const Walker& w, Vec3 feet, const Near& near)
{
    for (int i = 0; i < 8; ++i)
    {
        const Walk down = go(w, feet, { 0.0f, -w.radius * 0.0625f, 0.0f }, near);
        feet = feet + down.displacement;
        if (down.grounded)
        {
            return feet;
        }
    }
    return std::nullopt;
}

/// O `walk` nao serve para isto: entalado sob uma laje baixa, ele so nao anda.
bool fits(const Walker& w, const Vec3& feet, const Near& near)
{
    const auto touches = [&](const auto& box) {
        const auto touch = contact(standing(feet, w.height, w.radius), box);
        return touch && touch->depth > w.radius * 0.01f;
    };
    return std::ranges::none_of(near.boxes, touches) && std::ranges::none_of(near.turned, touches) &&
           (near.terrain.empty() || !touches(near.terrain));
}

/// Quem persegue `to` a partir de `from` chega? Mira de novo a cada passo, porque numa fresta se
/// chega escorregando pela parede. Em passos curtos, como os de um jogo: um comprido salta por
/// cima do ponto sem apoio que faz cair.
/// Soma a `steps` o que se subiu e desceu por degraus.
bool arrives(const Walker& w, const Vec3& from, const Vec3& to, const Near& near, float& steps)
{
    const float stride = w.radius * 0.125f;
    const float slack = w.radius * 0.05f; // encostado numa parede, para um fio antes
    const int   patience = 2 * static_cast<int>(std::ceil(aside(from, to) / stride));
    Vec3        at = from;
    for (int i = 0; i < patience && aside(at, to) >= slack; ++i)
    {
        const float left = aside(at, to);
        const Vec3  way = Vec3{ to.x - at.x, 0.0f, to.z - at.z } * (std::min(stride, left) / left);
        const Walk  step = go(w, at, way, near);
        at = at + step.displacement;
        if (!step.grounded)
        {
            const auto rest = near.terrain.empty() ? std::nullopt : settled(w, at, near);
            if (!rest)
            {
                return false;
            }
            at = *rest;
        }
        steps += std::fabs(step.stepped);
    }
    // Na quina de um degrau a altura depende de por onde se veio. Mais que um degrau e outro andar.
    return aside(at, to) < slack && std::fabs(at.y - to.y) <= w.stepHeight + slack;
}

/// Vai e volta? A volta se anda tambem: ha ida livre, morro abaixo, em que ela perde o apoio numa aresta.
bool bothWays(const Walker& w, const Vec3& a, const Vec3& b, const Near& near, float& steps)
{
    return arrives(w, a, b, near, steps) && arrives(w, b, a, near, steps);
}

struct Rest
{
    float feet;
    Vec3  normal; ///< do bloco, onde a ponta redonda se apoia
};

/// Onde ficaria quem descesse em cima do bloco, com o centro em `at`.
std::optional<Rest> restsOn(const Walker& w, const Vec3& at, const Obb& box, const Aabb& bounds)
{
    const float above = bounds.max.y + w.radius * 2.0f;
    const auto  hit = sweep({ { at.x, above, at.z }, { 0.0f, -1.0f, 0.0f }, above - bounds.min.y }, w.radius, box);
    return hit ? std::optional(Rest{ above - hit->distance - w.radius, hit->normal }) : std::nullopt;
}

/// O mesmo, no terreno.
std::optional<float> restsOn(const Walker& w, const Vec3& at, const Terrain& terrain)
{
    const auto here = heightAt(terrain, at.x, at.z);
    if (!here)
    {
        return std::nullopt;
    }
    // Em volta ele pode ser bem mais alto que ali.
    const auto rest = [&](const float above) { return sweep({ { at.x, above, at.z }, { 0.0f, -1.0f, 0.0f } }, w.radius, terrain); };
    float      above = *here + w.radius * 3.0f;
    auto       hit = rest(above);
    while (hit && hit->distance <= 0.0f)
    {
        above += w.radius * 4.0f;
        hit = rest(above);
    }
    return hit ? std::optional(above - hit->distance - w.radius) : std::nullopt;
}

/// Os dois na mesma face do bloco, e ela e chao?
bool onOneFace(const Walker& w, const Vec3& a, const Vec3& b, const Obb& box, const Aabb& bounds)
{
    const auto from = restsOn(w, a, box, bounds);
    const auto to = restsOn(w, b, box, bounds);
    return from && to && std::fabs(from->feet - a.y) < w.radius * 0.01f && std::fabs(to->feet - b.y) < w.radius * 0.01f &&
           from->normal.y >= std::cos(w.maxSlope) && dot(from->normal, to->normal) > 0.99999f;
}

/// Os dois no mesmo piso, reto ou de rampa, e nada mais no caminho: passa, e nao e preciso
/// andar. E o caso de quase todo o chao.
bool clear(const Walker& w, const Vec3& a, const Vec3& b, const Near& near)
{
    const float skin = w.radius * 0.001f;
    const Vec3  low = { std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z) };
    const Vec3  high = { std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z) };
    const auto  inTheWay = [&](const Aabb& box, const float above) {
        return box.max.y > above && box.min.y < high.y + w.height && box.min.x < high.x + w.radius &&
               box.max.x > low.x - w.radius && box.min.z < high.z + w.radius && box.max.z > low.z - w.radius;
    };
    // No terreno aberto passa-se sempre: em volta dos dois, nada e ingreme. Um bloco que o meio do
    // caminho descobrisse estaria no maximo o que se desce ate la abaixo dos pes.
    if (near.gentle.covers(low.x - w.radius, low.z - w.radius, high.x + w.radius, high.z + w.radius))
    {
        const float dip = low.y - aside(a, b) * std::tan(std::min(w.maxSlope, 1.4f)) - w.radius * 0.5f;
        const auto  close = [&](const Aabb& box) { return inTheWay(box, dip); };
        if (std::ranges::none_of(near.boxes, close) && std::ranges::none_of(near.bounds, close))
        {
            return true;
        }
    }
    if (!near.terrain.empty())
    {
        return false; // e perto dele so andando se sabe
    }
    const auto solid = [&](const Aabb& box) { return inTheWay(box, low.y - skin); };
    if (const auto ramp = std::ranges::find_if(near.bounds, solid); ramp != near.bounds.end())
    {
        const auto which = static_cast<std::size_t>(ramp - near.bounds.begin());
        return std::none_of(ramp + 1, near.bounds.end(), solid) && std::ranges::none_of(near.boxes, solid) &&
               onOneFace(w, a, b, near.turned[which], *ramp);
    }
    const auto holds = [&](const Aabb& box) {
        return std::fabs(box.max.y - a.y) <= skin && box.min.x <= low.x && box.max.x >= high.x && box.min.z <= low.z &&
               box.max.z >= high.z;
    };
    return std::fabs(a.y - b.y) < skin && std::ranges::any_of(near.boxes, holds) &&
           std::ranges::none_of(near.boxes, [&](const Aabb& box) { return inTheWay(box, a.y + skin); });
}

/// Ha piso sob o centro do corpo, a menos de um degrau?
bool supported(const Walker& w, const Vec3& at, const Near& near)
{
    if (std::ranges::any_of(near.boxes, [&](const Aabb& box) {
            return box.max.y <= at.y + w.radius * 0.05f && box.max.y >= at.y - w.stepHeight && at.x >= box.min.x &&
                   at.x <= box.max.x && at.z >= box.min.z && at.z <= box.max.z;
        }))
    {
        return true;
    }
    // Na rampa os pes ficam acima dela, ate quase meio raio.
    const Ray down = { at + Vec3{ 0.0f, w.radius * 0.05f, 0.0f }, { 0.0f, -1.0f, 0.0f }, w.stepHeight + w.radius * 0.5f };
    const auto holds = [&](const auto& solid) {
        const auto hit = raycast(down, solid);
        return hit && hit->normal.y >= std::cos(w.maxSlope) - 1e-3f;
    };
    return std::ranges::any_of(near.turned, holds) || (!near.terrain.empty() && holds(near.terrain));
}

} // namespace

NavMap::NavMap(const Solids& solids, const Walker& walker, const float cellSize)
    : m_walker(walker), m_cell(cellSize)
{
    if ((solids.boxes.empty() && solids.turned.empty() && solids.terrain.empty()) || !(walker.radius > 0.0f) || !(walker.height > 0.0f) || !(cellSize > 0.0f))
    {
        return;
    }
    Aabb       world = !solids.boxes.empty() ? solids.boxes.front() : !solids.turned.empty() ? around(solids.turned.front()) : around(solids.terrain);
    const auto hold = [&world](const Aabb& box) {
        world.min = { std::min(world.min.x, box.min.x), 0.0f, std::min(world.min.z, box.min.z) };
        world.max = { std::max(world.max.x, box.max.x), 0.0f, std::max(world.max.z, box.max.z) };
    };
    std::ranges::for_each(solids.boxes, hold);
    for (const Obb& box: solids.turned)
    {
        hold(around(box));
    }
    if (!solids.terrain.empty())
    {
        hold(around(solids.terrain));
    }
    m_climb = climbOf(walker, solids);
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

    m_first.assign(cell(0, m_rows) + 1, 0);
    const Cells all = { 0, 0, m_columns, m_rows };
    place(solids, all);
    link(solids, all);
    colour();
}

void NavMap::refresh(const Solids& solids, const Aabb& where)
{
    if (m_first.empty())
    {
        return;
    }
    // Ate onde um solido muda a resposta: o que o `place` e o `link` olham em volta de uma celula.
    // O lugar pode estar a meia celula do centro dela.
    const Cells placed = cellsNear(where, m_walker.radius + m_cell);
    const Cells linked = cellsNear(where, m_walker.radius + m_cell * 3.5f);
    if (linked.firstColumn >= linked.endColumn || linked.firstRow >= linked.endRow)
    {
        return;
    }
    // So o que essas celulas alcancam. O resto do mundo nao entra na conta.
    Near nearby(solids, m_walker);
    nearby.gather(where, (m_walker.radius + m_cell * 5.0f) * 2.0f);
    m_climb = climbOf(m_walker, solids);
    place(nearby.solids(), placed);
    link(nearby.solids(), linked);
    colour();
}

NavMap::Cells NavMap::cellsNear(const Aabb& where, const float reach) const
{
    const auto at = [this](const float along, const float corner, const int most) {
        return static_cast<int>(std::clamp(std::floor((along - corner) / m_cell), 0.0f, static_cast<float>(most)));
    };
    return { at(where.min.x - reach, m_corner.x, m_columns), at(where.min.z - reach, m_corner.z, m_rows),
             at(where.max.x + reach + m_cell, m_corner.x, m_columns), at(where.max.z + reach + m_cell, m_corner.z, m_rows) };
}

std::size_t NavMap::cell(const int column, const int row) const
{
    return static_cast<std::size_t>(row) * static_cast<std::size_t>(m_columns) + static_cast<std::size_t>(column);
}

void NavMap::place(const Solids& solids, const Cells& cells)
{
    // Os lugares ficam na ordem das celulas. Os que ja havia mudam de numero, e as ligacoes tambem.
    const auto            oldFirst = std::exchange(m_first, {});
    const auto            oldSpots = std::exchange(m_spots, {});
    const auto            oldExact = std::exchange(m_exact, {});
    const auto            oldLedge = std::exchange(m_ledge, {});
    std::vector<uint32_t> renumbered(oldSpots.size(), kNone);

    // Cada linha de celulas por si, e depois todas em fila: assim elas se dividem entre os nucleos.
    struct Row
    {
        std::vector<uint32_t> first; ///< onde comeca cada celula, dentro desta linha
        std::vector<Spot>     spots;
        std::vector<char>     ledge; ///< e nao `bool`: cada um no seu byte
    };
    struct Worker
    {
        Near               near;
        std::vector<float> tops;
    };
    const int        across = cells.endColumn - cells.firstColumn;
    const int        down = cells.endRow - cells.firstRow;
    std::vector<Row> rows(static_cast<std::size_t>(std::max(down, 0)));
    inParallel(down, across * down >= kWorthSharing, Worker{ Near(solids, m_walker), {} }, [&](Worker& worker, const int index) {
        auto& [near, tops] = worker;
        Row&      found = rows[static_cast<std::size_t>(index)];
        const int row = cells.firstRow + index;
        for (int column = cells.firstColumn; column < cells.endColumn; ++column)
        {
            found.first.push_back(static_cast<uint32_t>(found.spots.size()));
            const std::size_t first = found.spots.size();
            const Vec3 centre = m_corner + Vec3{ (static_cast<float>(column) + 0.5f) * m_cell, 0.0f,
                                                 (static_cast<float>(row) + 0.5f) * m_cell };
            near.gather(centre, m_walker.radius + m_cell);
            const float around = m_walker.radius + m_cell;
            if (near.boxes.empty() && near.turned.empty() &&
                near.gentle.covers(centre.x - around, centre.z - around, centre.x + around, centre.z + around))
            {
                // Terreno aberto: fica em pe onde pousa.
                if (const auto feet = restsOn(m_walker, centre, near.terrain))
                {
                    Spot spot = { .position = { centre.x, *feet, centre.z } };
                    spot.neighbours.fill(kNone);
                    found.spots.push_back(spot);
                    found.ledge.push_back(false);
                }
                continue;
            }
            tops.clear();
            if (const auto feet = near.terrain.empty() ? std::nullopt : restsOn(m_walker, centre, near.terrain))
            {
                // Ao pe de um paredao a ponta redonda toca nele antes do chao.
                tops.push_back(*feet);
                tops.push_back(*heightAt(near.terrain, centre.x, centre.z));
            }
            for (const Aabb& box: near.boxes)
            {
                tops.push_back(box.max.y);
            }
            for (std::size_t i = 0; i < near.turned.size(); ++i)
            {
                if (const auto rest = restsOn(m_walker, centre, near.turned[i], near.bounds[i]))
                {
                    tops.push_back(rest->feet);
                }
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
                    const Walk drop = go(m_walker, from, { 0.0f, -lift - m_walker.radius * 0.01f, 0.0f }, near);
                    // Empurrado por uma parede, vale onde parou, se ainda e nesta celula: e o que
                    // acha passagens justas que o meio da celula nao acerta.
                    Vec3 at = from + drop.displacement;
                    if (lift > 0.0f && drop.grounded && !near.terrain.empty())
                    {
                        at = settled(m_walker, at, near).value_or(at);
                    }
                    const float rise = at.y - top;
                    if (!drop.grounded || rise < -m_walker.radius * 0.05f || rise > m_walker.stepHeight ||
                        std::fabs(at.x - centre.x) > m_cell * 0.5f || std::fabs(at.z - centre.z) > m_cell * 0.5f || !fits(m_walker, at, near))
                    {
                        continue;
                    }
                    // A menos de um degrau e o mesmo lugar: cada vizinha so guarda um.
                    const bool known = std::any_of(found.spots.begin() + static_cast<std::ptrdiff_t>(first), found.spots.end(),
                                                   [&](const Spot& s) { return std::fabs(s.position.y - at.y) <= m_walker.stepHeight; });
                    if (!known)
                    {
                        Spot spot = { .position = at };
                        spot.neighbours.fill(kNone);
                        found.spots.push_back(spot);
                        found.ledge.push_back(!supported(m_walker, at, near));
                    }
                    break;
                }
            }
        }
        found.first.push_back(static_cast<uint32_t>(found.spots.size()));
    });

    m_first.reserve(oldFirst.size());
    m_spots.reserve(oldSpots.size());
    for (int row = 0; row < m_rows; ++row)
    {
        for (int column = 0; column < m_columns; ++column)
        {
            m_first.push_back(static_cast<uint32_t>(m_spots.size()));
            if (!cells.has(column, row))
            {
                for (uint32_t i = oldFirst[cell(column, row)]; i < oldFirst[cell(column, row) + 1]; ++i)
                {
                    renumbered[i] = static_cast<uint32_t>(m_spots.size());
                    m_spots.push_back(oldSpots[i]);
                    m_exact.push_back(oldExact[i]);
                    m_ledge.push_back(oldLedge[i]);
                }
                continue;
            }
            const Row& found = rows[static_cast<std::size_t>(row - cells.firstRow)];
            const auto at = static_cast<std::size_t>(column - cells.firstColumn);
            for (uint32_t i = found.first[at]; i < found.first[at + 1]; ++i)
            {
                m_spots.push_back(found.spots[i]);
                m_exact.push_back(0);
                m_ledge.push_back(found.ledge[i] != 0);
            }
        }
    }
    m_first.push_back(static_cast<uint32_t>(m_spots.size()));
    for (Spot& spot: m_spots)
    {
        for (uint32_t& next: spot.neighbours)
        {
            next = next == kNone ? kNone : renumbered[next]; // quem sumiu nao tem numero
        }
    }
}

void NavMap::unlink(const uint32_t spot, const std::size_t way)
{
    const uint32_t other = std::exchange(m_spots[spot].neighbours[way], kNone);
    std::atomic_ref(m_exact[spot]).fetch_and(static_cast<uint8_t>(~(1u << way)));
    if (other != kNone)
    {
        m_spots[other].neighbours[way ^ 1] = kNone;
        std::atomic_ref(m_exact[other]).fetch_and(static_cast<uint8_t>(~(1u << (way ^ 1))));
    }
}

void NavMap::link(const Solids& solids, const Cells& cells)
{
    Walker careful = m_walker;
    careful.stepHeight = std::max(0.0f, m_walker.stepHeight - m_walker.radius * 0.125f * m_climb);
    const int across = cells.endColumn - cells.firstColumn;
    const int down = cells.endRow - cells.firstRow;
    // Cada ligacao e de uma celula so, a de onde ela sai. So o byte de `m_exact` e dividido, um bit para cada.
    inParallel(down, across * down >= kWorthSharing, Near(solids, m_walker), [&](Near& near, const int index) {
        const int row = cells.firstRow + index;
        for (int column = cells.firstColumn; column < cells.endColumn; ++column)
        {
            const std::size_t here = cell(column, row);
            if (m_first[here] == m_first[here + 1])
            {
                continue;
            }
            // Ate a vizinha da diagonal, e mais o corpo.
            near.gather(m_spots[m_first[here]].position, m_walker.radius + m_cell * 3.0f);
            for (std::size_t way = 0; way < 8; way += 2) // a outra metade e a volta
            {
                for (uint32_t a = m_first[here]; a < m_first[here + 1]; ++a)
                {
                    unlink(a, way);
                }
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
                        float steps = 0.0f;
                        const Vec3& from = m_spots[a].position;
                        const Vec3& to = m_spots[b].position;
                        if (m_spots[a].neighbours[way] == kNone && m_spots[b].neighbours[way ^ 1] == kNone &&
                            (clear(m_walker, from, to, near) || bothWays(m_walker, from, to, near, steps)))
                        {
                            // Um degrau ao lado de uma rampa: a altura dos pes depende de por onde se
                            // vem. So vale se couber com folga, e de meio a meio de celula.
                            const bool beside = near.hilly() && steps > m_walker.stepHeight * 0.1f;
                            if (beside && !bothWays(careful, from, to, near, steps))
                            {
                                continue;
                            }
                            m_spots[a].neighbours[way] = b;
                            m_spots[b].neighbours[way ^ 1] = a;
                            if (beside)
                            {
                                std::atomic_ref(m_exact[a]).fetch_or(static_cast<uint8_t>(1u << way));
                                std::atomic_ref(m_exact[b]).fetch_or(static_cast<uint8_t>(1u << (way ^ 1)));
                            }
                        }
                    }
                }
            }
        }
    });
}

void NavMap::colour()
{
    m_islands = 0;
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

bool NavMap::lost(const uint32_t spot) const
{
    return std::ranges::all_of(m_spots[spot].neighbours, [](const uint32_t n) { return n == kNone; });
}

uint32_t NavMap::wayOut(const Vec3& feet, const uint32_t island) const
{
    const float reach = m_walker.radius * 2.0f;
    const Cells around = cellsNear({ feet, feet }, reach);
    uint32_t    best = kNone;
    float       least = std::numeric_limits<float>::infinity();
    for (int row = around.firstRow; row < around.endRow; ++row)
    {
        for (uint32_t i = m_first[cell(around.firstColumn, row)]; i < m_first[cell(around.endColumn, row)]; ++i)
        {
            const Vec3  to = m_spots[i].position - feet;
            const float far = std::hypot(to.x, to.z) + (m_spots[i].island == island ? 0.0f : reach);
            if (far < least && std::hypot(to.x, to.z) <= reach && to.y <= m_walker.radius * 0.05f &&
                to.y >= -m_walker.stepHeight - m_walker.radius && !lost(i))
            {
                least = far;
                best = i;
            }
        }
    }
    return best;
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
    bool     alone = true;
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
                // Perto numa rampa pode ser bem mais alto. Mas de uma ilha a outra nao: seria tomar
                // o pe de um degrau alto pelo topo dele.
                const float slope = island == kNone ? m_climb * std::sqrt(far) : 0.0f;
                const float rise = std::max(0.0f, std::fabs(to.y) - slope);
                // Na quina de um bloco girado sobra lugar sem vizinha nenhuma, por onde o corpo so
                // passa. Ele responde se nao houver outro.
                const bool stray = m_climb > 0.0f && lost(i);
                if (rise <= m_walker.stepHeight + m_walker.radius * 0.05f && (stray == alone ? far < least : alone) &&
                    (island == kNone || (m_spots[i].island == island && far < m_walker.radius * m_walker.radius &&
                                          rise < m_walker.stepHeight * 0.5f)))
                {
                    least = far;
                    best = i;
                    alone = stray;
                }
            }
        }
    }
    return best;
}

} // namespace cengine::navigation3d
