#pragma once

#include <cengine/collision3d/Shapes.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

// Onde esta cada bloco, para nao perguntar a todos. Num lugar com mais de uns cinquenta blocos, monte um ao
// carregar e entregue junto:
//
//     const Index  indice{ Solids{ caixas, giradas, terreno } };   // uma vez
//     const Solids lugar{ caixas, giradas, terreno, &indice };     // e dai em diante este
//     walk(corpo, velocidade, dt, lugar);                          // a mesma resposta, sem olhar os de longe
//
// **A resposta e a mesma, bit a bit,** com ele ou sem ele. So o preco muda.

namespace cengine::collision3d {

/// Uma arvore de caixas: cada galho diz o espaco que os blocos dele ocupam, e o que esta longe se descarta de
/// uma vez.
///
/// Ele nao guarda os blocos: guarda onde estavam. **Mudou um de lugar? `update`.** Entrou ou saiu um? Monte
/// outro; enquanto isso, um indice com a conta errada de blocos e ignorado.
class Index
{
public:
    Index() = default;
    explicit Index(const Solids& solids);

    /// O bloco `which`, de `solids.boxes` ou de `solids.turned`, mudou de lugar ou de tamanho. Barato: pode ser a
    /// cada passo. Se muitos forem para longe de onde estavam, montar de novo responde mais depressa.
    void update(const Solids& solids, std::size_t which, bool turned = false);

    /// Foi montado com esta quantidade de blocos?
    [[nodiscard]] bool fits(const Solids& solids) const
    {
        return !m_nodes.empty() && m_straight == solids.boxes.size() && m_spots.size() == m_straight + solids.turned.size();
    }

    /// Junta a `found`, em ordem, os que tocam `area`, com uma folga de arredondamento. Primeiro os retos; um
    /// girado vale o lugar dele mais a quantidade de retos.
    void collect(const Aabb& area, std::vector<std::uint32_t>& found) const;

    /// `ask(qual, limite)` para os que um raio engordado em `radius` pode tocar antes de `limite`, e devolve o novo
    /// limite. Os mais perto vem antes.
    template <class Ask>
    void along(const Vec3& origin, const Vec3& direction, float radius, float limit, Ask&& ask) const;

private:
    struct Node
    {
        Aabb          bounds;
        std::uint32_t first = 0; ///< o primeiro filho, e o outro vem depois dele; numa folha, o primeiro em `m_items`
        std::uint32_t count = 0; ///< numa folha, quantos blocos; num galho, zero
    };

    void split(std::uint32_t node, std::uint32_t first, std::uint32_t count);
    void fit(std::uint32_t node); ///< o espaco de um galho ou de uma folha, pelo que ha dentro

    std::vector<Node>          m_nodes;   ///< o primeiro e o tronco
    std::vector<std::uint32_t> m_parents; ///< de cada um de `m_nodes`
    std::vector<std::uint32_t> m_items;   ///< os blocos, folha a folha
    std::vector<std::uint32_t> m_leaves;  ///< em que folha esta cada bloco
    std::vector<Aabb>          m_spots;   ///< o espaco de cada bloco
    std::size_t                m_straight = 0; ///< quantos retos
};

template <class Ask>
void Index::along(const Vec3& origin, const Vec3& direction, const float radius, float limit, Ask&& ask) const
{
    // Um zero na direcao vira um numero enorme, e nao infinito: infinito vezes zero nao e numero.
    const auto over = [](const float d) { return d != 0.0f ? 1.0f / d : 1e30f; };
    const Vec3 inverse = { over(direction.x), over(direction.y), over(direction.z) };
    const Vec3 fat = { radius, radius, radius };
    // Onde o raio entra, ou infinito se erra. Na duvida, entra: quem decide e o bloco.
    const auto enter = [&](const Aabb& box) {
        const Vec3  a = box.min - fat - origin;
        const Vec3  b = box.max + fat - origin;
        float       in = 0.0f;
        float       out = std::numeric_limits<float>::infinity();
        const auto  cut = [&](const float low, const float high, const float inv) {
            const float t0 = low * inv;
            const float t1 = high * inv;
            in = t0 < t1 ? (t0 > in ? t0 : in) : (t1 > in ? t1 : in);
            const float end = t0 < t1 ? t1 : t0;
            out = end < out ? end : out;
        };
        cut(a.x, b.x, inverse.x);
        cut(a.y, b.y, inverse.y);
        cut(a.z, b.z, inverse.z);
        return in <= out * 1.00001f + 1e-5f ? in * 0.99999f - 1e-5f : std::numeric_limits<float>::infinity();
    };

    struct Later
    {
        std::uint32_t node;
        float         at;
    };
    Later       stack[64];
    std::size_t waiting = 0;
    if (!m_nodes.empty())
    {
        stack[waiting++] = { 0, enter(m_nodes[0].bounds) };
    }
    while (waiting > 0)
    {
        const Later now = stack[--waiting];
        if (!(now.at <= limit))
        {
            continue;
        }
        const Node& node = m_nodes[now.node];
        if (node.count > 0)
        {
            for (std::uint32_t i = node.first; i < node.first + node.count; ++i)
            {
                if (enter(m_spots[m_items[i]]) <= limit)
                {
                    limit = ask(m_items[i], limit);
                }
            }
            continue;
        }
        Later closer = { node.first, enter(m_nodes[node.first].bounds) };
        Later farther = { node.first + 1, enter(m_nodes[node.first + 1].bounds) };
        if (farther.at < closer.at)
        {
            const Later swapped = closer;
            closer = farther;
            farther = swapped;
        }
        for (const Later& next: { farther, closer })
        {
            if (next.at <= limit)
            {
                stack[waiting++] = next; // no maximo um a mais por andar, e metade dos blocos some a cada um
            }
        }
    }
}

} // namespace cengine::collision3d
