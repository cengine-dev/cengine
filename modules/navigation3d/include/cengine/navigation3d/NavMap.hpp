#pragma once

#include <cengine/collision3d/Shapes.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

// EXPERIMENTAL: pode mudar entre versoes 0.x.
//
// Por onde um corpo pode andar, tirado so das caixas da colisao:
//
//     const NavMap mapa{ caixas, { .radius = 0.4f, .height = 1.8f, .stepHeight = 0.35f } };
//     const auto aqui = mapa.nearest(inimigo), ali = mapa.nearest(jogador);
//     if (aqui != NavMap::kNone && ali != NavMap::kNone && mapa.spots()[aqui].island == mapa.spots()[ali].island)
//         ... // da para ir andando de um ao outro
//
// Ninguem declara escada nem patamar. Quem diz onde se cabe e por onde se passa e o
// `collision3d::walk`: ande com ele, e com as mesmas medidas, e o corpo passa onde o mapa diz.

namespace cengine::navigation3d {

using math3d::Vec3;

/// O corpo que vai andar. Cada tamanho de corpo pede um mapa.
struct Walker
{
    float radius = 0.4f;
    float height = 1.8f;
    float stepHeight = 0.35f; ///< o mesmo que se passa ao `walk`
};

/// Um lugar onde o corpo fica em pe.
struct Spot
{
    Vec3                    position = {};   ///< onde ficam os pes
    std::array<uint32_t, 8> neighbours = {}; ///< aonde se vai e de onde se volta andando, ou `kNone`
    uint32_t                island = 0;      ///< dois lugares se alcancam se estao na mesma
};

class NavMap
{
public:
    static constexpr uint32_t kNone = 0xffffffffu;

    /// Olha um ponto a cada `cellSize`, nos dois lados. Meio raio do corpo e um bom comeco:
    /// menor acha passagens mais justas, e custa com o quadrado.
    ///
    /// Copia o que precisa: as caixas podem ir embora depois. Se elas mudarem, monte outro.
    ///
    /// Fica vazio sem caixas, com raio, altura ou celula que nao sejam positivos, ou com
    /// mais de 4 milhoes de pontos a olhar.
    NavMap(std::span<const collision3d::Aabb> solids, const Walker& walker, float cellSize = 0.2f);

    [[nodiscard]] std::span<const Spot> spots() const { return m_spots; }
    [[nodiscard]] uint32_t              islands() const { return m_islands; }

    /// O lugar mais perto de quem esta com os pes ali, a ate uma celula e um degrau. Ou `kNone`:
    /// no ar, dentro de uma caixa ou fora do mundo.
    [[nodiscard]] uint32_t nearest(const Vec3& feet) const;

private:
    void place(std::span<const collision3d::Aabb> solids);
    void link(std::span<const collision3d::Aabb> solids);
    void colour();

    /// Os lugares de uma celula: `m_first[c]` ate `m_first[c + 1]`.
    [[nodiscard]] std::size_t cell(int column, int row) const;

    Walker                m_walker;
    float                 m_cell = 0.0f;
    Vec3                  m_corner = {}; ///< o canto da primeira celula
    int                   m_columns = 0; ///< ao longo de X
    int                   m_rows = 0;    ///< ao longo de Z
    uint32_t              m_islands = 0;
    std::vector<uint32_t> m_first;
    std::vector<Spot>     m_spots;
};

} // namespace cengine::navigation3d
