#pragma once

#include <cengine/collision3d/Index.hpp>

#include <cmath>
#include <limits>

// Interno: os blocos em volta de um corpo que anda, tirados do indice. Sem indice, sao todos.

namespace cengine::collision3d {

class Nearby
{
public:
    /// `spare`: quanto o corpo deve andar. Com essa folga pergunta-se ao indice uma vez so.
    Nearby(const Solids& world, const float spare)
        : m_world(world), m_close(world), m_indexed(world.index && world.index->fits(world)), m_spare(spare)
    {
    }

    Nearby(const Nearby&) = delete; // `m_close` aponta para dentro dele
    Nearby& operator=(const Nearby&) = delete;

    /// Ha bloco girado ou terreno no mundo? No mundo todo, e nao so aqui perto: e o que muda o jeito de andar.
    [[nodiscard]] bool hilly() const { return !m_world.turned.empty() || !m_world.terrain.empty(); }

    /// O que esta a ate `reach` deste ponto, visto de cima. Na mesma ordem do mundo.
    [[nodiscard]] const Solids& at(const float x, const float z, const float reach)
    {
        if (m_indexed && !(x - reach >= m_area.min.x && x + reach <= m_area.max.x && z - reach >= m_area.min.z && z + reach <= m_area.max.z))
        {
            gather(x, z, reach + m_spare);
        }
        return m_close;
    }

    /// Qual bloco do mundo e cada um dos que `at` devolveu: os retos e depois os girados.
    [[nodiscard]] std::size_t straight(const std::size_t i) const { return m_indexed ? m_which[i] : i; }
    [[nodiscard]] std::size_t turned(const std::size_t i) const
    {
        return m_indexed ? m_which[m_boxes.size() + i] - m_world.boxes.size() : i;
    }

private:
    void gather(const float x, const float z, const float reach)
    {
        constexpr float kFar = std::numeric_limits<float>::infinity();
        m_area = { { x - reach, -kFar, z - reach }, { x + reach, kFar, z + reach } };
        m_which.clear();
        m_boxes.clear();
        m_turned.clear();
        m_world.index->collect(m_area, m_which);
        for (const std::uint32_t i: m_which)
        {
            if (i < m_world.boxes.size())
            {
                m_boxes.push_back(m_world.boxes[i]);
            }
            else
            {
                m_turned.push_back(m_world.turned[i - m_world.boxes.size()]);
            }
        }
        m_close = Solids{ m_boxes, m_turned, m_world.terrain };
    }

    Solids                     m_world;
    Solids                     m_close;
    bool                       m_indexed;
    float                      m_spare;
    Aabb                       m_area = { { 1.0f, 0.0f, 1.0f }, { -1.0f, 0.0f, -1.0f } }; ///< nada ainda
    std::vector<std::uint32_t> m_which;
    std::vector<Aabb>          m_boxes;
    std::vector<Obb>           m_turned;
};

} // namespace cengine::collision3d
