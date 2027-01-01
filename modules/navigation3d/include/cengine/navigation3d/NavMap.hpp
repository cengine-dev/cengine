#pragma once

#include <cengine/collision3d/Shapes.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

// Por onde um corpo pode andar, tirado so do que e solido na colisao:
//
//     const NavMap mapa{ caixas, { .radius = 0.4f, .height = 1.8f, .stepHeight = 0.35f } };
//     const Path caminho = mapa.path(inimigo, jogador);
//     for (const Vec3& ponto: caminho.points)
//         ... // ande ate ele, e depois ao proximo
//
// Para perseguir quem anda, use o `Follower`.
//
// Ninguem declara escada, rampa nem patamar. Quem diz onde se cabe e por onde se passa e o
// `collision3d::walk`: ande com ele, e com as mesmas medidas, e o corpo passa onde o mapa diz.

namespace cengine::navigation3d {

using math3d::Vec3;

/// O corpo que vai andar. Cada tamanho de corpo pede um mapa.
struct Walker
{
    float radius = 0.4f;
    float height = 1.8f;
    float stepHeight = 0.35f; ///< o mesmo que se passa ao `walk`
    float maxSlope = 0.785398f; ///< o mesmo que se passa ao `walk`: a rampa mais inclinada que ele sobe, em radianos
};

/// Um lugar onde o corpo fica em pe.
struct Spot
{
    Vec3                    position = {};   ///< onde ficam os pes
    std::array<uint32_t, 8> neighbours = {}; ///< aonde se vai e de onde se volta andando, ou `kNone`
    uint32_t                island = 0;      ///< dois lugares se alcancam se estao na mesma
};

struct Path
{
    /// Por onde ir, em linha reta de um ao outro, sem o ponto de partida. O ultimo e o
    /// destino, ou o lugar mais perto dele aonde se chega. Vazio: quem parte esta fora do mapa.
    std::vector<Vec3> points;
    bool              reaches = false; ///< chega mesmo ao destino?
};

class NavMap
{
public:
    static constexpr uint32_t kNone = 0xffffffffu;

    /// Olha um ponto a cada `cellSize`, nos dois lados. Meio raio do corpo e um bom comeco:
    /// menor custa com o quadrado, e maior que o raio pode perder uma passagem justa.
    ///
    /// Copia o que precisa: as caixas podem ir embora depois. Se elas mudarem, veja `refresh`.
    ///
    /// Fica vazio sem caixas nem terreno, com raio, altura ou celula que nao sejam positivos, ou com
    /// mais de 4 milhoes de pontos a olhar.
    NavMap(const collision3d::Solids& solids, const Walker& walker, float cellSize = 0.2f);

    /// O mundo mudou, mas so dentro de `where`: uma porta fechou, uma ponte sumiu. Refaz so esse
    /// pedaco, e o mapa fica **igual ao montado do zero** com `solids`, que e o mundo todo de agora.
    ///
    ///     mapa.refresh(semAPonte, ponte);  // quando ela comeca a sair
    ///     mapa.refresh(comAPonte, ponte);  // quando ela volta ao lugar
    ///
    /// `where` cobre o que saiu e o que entrou. Um bloco que vai longe pede duas chamadas, uma para
    /// cada ponta. Enquanto ele anda, deixe-o fora do mapa: por ali nao se passa.
    ///
    /// O mapa nao cresce: monte-o com o mundo do tamanho que ele vai ter. Os numeros dos lugares e
    /// das ilhas mudam. Um `Path` pedido antes continua valendo, mas pode passar por onde ja nao da.
    void refresh(const collision3d::Solids& solids, const collision3d::Aabb& where);

    [[nodiscard]] std::span<const Spot> spots() const { return m_spots; }
    [[nodiscard]] uint32_t              islands() const { return m_islands; }

    /// O lugar mais perto de quem esta com os pes ali, a ate uma celula e um degrau. Ou `kNone`:
    /// no ar, dentro de uma caixa ou fora do mundo.
    [[nodiscard]] uint32_t nearest(const Vec3& feet) const;

    /// Por onde ir de um ponto a outro. A mesma pergunta da sempre a mesma resposta.
    ///
    /// Siga os pontos com o `walk`, mirando de novo a cada passo, porque rente a uma quina o corpo
    /// desliza. Atras de quem anda, pergunte outra vez umas cinco vezes por segundo, como faz o
    /// `Follower`: a cada passo custa muito mais, e as vezes o corpo fica indo e vindo.
    [[nodiscard]] Path path(const Vec3& from, const Vec3& to) const;

    /// Ate onde se anda de `from` em linha reta para `to`, visto de cima: `to` na altura do chao dali, ou o ultimo
    /// lugar antes do que barra. Nada se `from` esta fora do mapa.
    [[nodiscard]] std::optional<Vec3> straight(const Vec3& from, const Vec3& to) const;

private:
    /// As celulas de uma coluna e de uma linha ate antes de outras.
    struct Cells
    {
        int firstColumn;
        int firstRow;
        int endColumn;
        int endRow;

        [[nodiscard]] bool has(const int column, const int row) const
        {
            return column >= firstColumn && column < endColumn && row >= firstRow && row < endRow;
        }
    };
    /// As que tem o centro a ate `reach` de `where`, ou uma a mais.
    [[nodiscard]] Cells cellsNear(const collision3d::Aabb& where, float reach) const;

    /// Acha os lugares daquelas celulas. Os outros ficam, com as suas ligacoes.
    void place(const collision3d::Solids& solids, const Cells& cells);
    /// Refaz as ligacoes que saem delas para +X e +Z. As outras sao da vizinha.
    void link(const collision3d::Solids& solids, const Cells& cells);
    void unlink(uint32_t spot, std::size_t way);
    void colour();

    /// Os lugares de uma celula: `m_first[c]` ate `m_first[c + 1]`.
    [[nodiscard]] std::size_t cell(int column, int row) const;
    [[nodiscard]] int         columnOf(uint32_t spot) const;
    [[nodiscard]] int         rowOf(uint32_t spot) const;

    /// O mais perto que seja daquela ilha, a menos de um raio e de meio degrau: do outro lado
    /// de uma parede sao dois raios, e o que nao se sobe e mais que um degrau. Ou de qualquer
    /// ilha, com `kNone`.
    [[nodiscard]] uint32_t nearestIn(const Vec3& feet, uint32_t island) const;
    /// Sem vizinha nenhuma: um encaixe, entre uma parede e uma face ingreme, por onde o corpo so passa.
    [[nodiscard]] bool lost(uint32_t spot) const;
    /// Para onde sair de um encaixe: o lugar com vizinhas mais perto, a ate um corpo de distancia e nao
    /// acima dos pes. Da ilha `island`, se houver. Ou `kNone`.
    [[nodiscard]] uint32_t wayOut(const Vec3& feet, uint32_t island) const;
    /// Em linha reta, de um ponto `feet` na celula de `from`, ate `to`, que fica na coluna e na linha dadas. `at` e o ultimo lugar.
    struct Line
    {
        uint32_t at = kNone;
        bool     arrived = false;
    };
    [[nodiscard]] Line along(const Vec3& feet, uint32_t from, const Vec3& to, int lastColumn, int lastRow) const;
    /// Vai-se em linha reta ate `to`, de um ponto `feet` que fica na celula de `from`?
    [[nodiscard]] bool sees(const Vec3& feet, uint32_t from, uint32_t to) const;

    Walker                m_walker;
    float                 m_cell = 0.0f;
    float                 m_climb = 0.0f; ///< quanto uma rampa sobe por metro, no maximo. Zero sem bloco girado
    Vec3                  m_corner = {}; ///< o canto da primeira celula
    int                   m_columns = 0; ///< ao longo de X
    int                   m_rows = 0;    ///< ao longo de Z
    uint32_t              m_islands = 0;
    std::vector<uint32_t> m_first;
    std::vector<Spot>     m_spots;
    std::vector<uint8_t>  m_exact; ///< para que vizinhas (um bit cada) so se vai de meio a meio de celula
    std::vector<bool>     m_ledge; ///< com o centro para fora do que o apoia, um para cada lugar
};

} // namespace cengine::navigation3d
