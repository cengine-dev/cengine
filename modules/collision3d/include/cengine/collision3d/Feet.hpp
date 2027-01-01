#pragma once

#include <cengine/collision3d/Shapes.hpp>

#include <array>
#include <cstddef>
#include <span>

// Onde poe os pes quem anda em chao torto. Como se usa: `docs/pes-no-chao.md`.
//
// A animacao foi feita no plano. Isto acha o chao embaixo de cada pe e diz quanto o corpo baixa, para onde vai cada
// tornozelo e como o pe se inclina. Quem dobra a perna ate la e o `math3d::bend`.
//
//     Feet m_pes; // um por corpo
//     const Feet::Pose p = m_pes.plant(pernas, frente, posicao.y, solidos, dt); // todo quadro, depois da animacao
//     // desenhe o corpo `p.drop` abaixo, leve cada tornozelo a `p.feet[i].ankle` e incline o pe por `.tilt`
//
// So o desenho usa. A posicao do corpo, que e das regras, nao muda.

namespace cengine::collision3d {

/// Uma perna como a animacao a deixou, no mundo.
struct Leg
{
    Vec3  hip = {};
    Vec3  ankle = {};
    float length = 0.0f; ///< a coxa mais a canela
};

/// Em metros, para um corpo de 1,8. Quem e maior usa o `scaled`.
struct FeetSettings
{
    float toe = 0.20f;   ///< do tornozelo a ponta
    float heel = 0.10f;  ///< do tornozelo ao fim do calcanhar
    float half = 0.09f;  ///< metade da largura do pe
    float up = 0.40f;    ///< ate onde se procura chao acima do corpo. O que comeca mais alto e parede
    float down = 0.45f;  ///< e abaixo. Mais fundo e buraco, e o pe fica como na animacao
    float maxSlope = 0.95f; ///< em radianos. Mais inclinado nao e lugar de por o pe
    float sharpness = 30.0f; ///< quao depressa um salto do chao, como a quina de um degrau, some do desenho
    float lower = 14.0f; ///< quao depressa o corpo desce ate o pe alcancar
    float raise = 3.0f;  ///< e quao depressa volta. Mais devagar, ou ele quica a cada passo
    float settle = 12.0f;  ///< quao depressa os pes largam o chao, e voltam a ele
};

/// As medidas de um corpo `times` vezes maior. O tempo e o mesmo.
[[nodiscard]] FeetSettings scaled(FeetSettings settings, float times);

/// Os pes de **um** corpo. Lembra do quadro anterior, para um degrau nao dar tranco.
class Feet
{
public:
    static constexpr std::size_t kMost = 4;

    struct Foot
    {
        Vec3         ankle = {};  ///< onde o tornozelo tem de estar, no mundo
        math3d::Quat tilt = {};   ///< por cima da inclinacao que o pe ja tem na animacao
        bool         ground = false; ///< ha chao ao alcance
    };
    struct Pose
    {
        float                   drop = 0.0f; ///< quanto o corpo desce. Zero ou negativo
        std::array<Foot, kMost> feet = {};
    };

    /// `forward` e para onde o corpo olha, no plano, e `floor` a altura em que ele e desenhado: a que a animacao
    /// chama de chao.
    ///
    /// A altura que o pe tem na animacao se soma a do chao: quem apoia toca, e quem avanca passa por cima. O corpo so
    /// desce, e so o que falta para a perna alcancar. **No plano nada muda.** Alem de `kMost` pernas, as outras ficam
    /// de fora.
    ///
    /// `standing` falso e de quem esta no ar, ou caido: a correcao some aos poucos, e volta igual.
    ///
    /// Acompanha sem atraso a ladeira e o chao que se move com o corpo. So o **salto** e espalhado no tempo.
    [[nodiscard]] Pose plant(std::span<const Leg> legs, const Vec3& forward, float floor, const Solids& solids, float dt,
                             const FeetSettings& settings = {}, bool standing = true);

    /// O corpo apareceu noutro lugar: o proximo `plant` comeca do que achar la.
    void reset() { m_known = false; }

private:
    struct Memory
    {
        Vec3  at = {};     ///< o tornozelo da animacao
        float ground = 0.0f;
        Vec3  normal = { 0.0f, 1.0f, 0.0f };
        float lag = 0.0f;  ///< o que ainda falta sumir de um salto
        Vec3  shown = { 0.0f, 1.0f, 0.0f }; ///< a normal, alisada
    };

    std::array<Memory, kMost> m_feet = {};
    float                     m_drop = 0.0f;
    float                     m_hold = 1.0f; ///< quanto da correcao vale agora
    float                     m_floor = 0.0f;
    bool                      m_known = false;
};

} // namespace cengine::collision3d
