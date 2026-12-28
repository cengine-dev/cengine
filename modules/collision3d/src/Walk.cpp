#include <cengine/collision3d/Walk.hpp>

#include <cengine/collision3d/Slide.hpp>

#include "PushOut.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

namespace cengine::collision3d {
namespace {

using namespace math3d;

/// O mesmo teto do `slide`.
constexpr float kMaxSteps = 100000.0f;

/// Nenhum topo de caixa e mais baixo que isto.
constexpr float kNothing = -std::numeric_limits<float>::infinity();

/// O corpo em pe, e as caixas em volta. A forma e a da capsula; o que muda em relacao
/// ao `slide` e a direcao das respostas: parede so de lado, chao e teto so na vertical.
struct Standing
{
    Vec3                  axis; ///< a altura nao conta
    float                 low;  ///< o centro da ponta de baixo
    float                 high; ///< o da de cima
    float                 radius;
    std::span<const Aabb> solids;
    float                 step; ///< ate quanto um degrau se sobe andando

    /// Folga em que os pes ja contam como no chao, e que absorve arredondamento.
    [[nodiscard]] float skin() const { return radius * 0.01f; }
    [[nodiscard]] float feet(const Vec3& at) const { return low + at.y - radius; }
    [[nodiscard]] float head(const Vec3& at) const { return high + at.y + radius; }

    /// Do eixo do corpo ate a caixa, visto de cima, ao quadrado.
    [[nodiscard]] float aside2(const Aabb& box, const Vec3& at) const
    {
        const Vec3  p = axis + at;
        const float dx = p.x - std::clamp(p.x, box.min.x, box.max.x);
        const float dz = p.z - std::clamp(p.z, box.min.z, box.max.z);
        return dx * dx + dz * dz;
    }

    /// A caixa esta sob (ou sobre) o miolo do corpo? E o miolo que apoia: com a capsula
    /// inteira, o corpo pararia no ar ao lado da beirada.
    [[nodiscard]] bool holds(const Aabb& box, const Vec3& at) const
    {
        return aside2(box, at) <= radius * radius * 0.25f;
    }

    struct Ground
    {
        float tread;  ///< o piso sob o miolo
        float height; ///< onde os pes ficam: no piso, ou mais alto, sobre a quina de um degrau
    };

    /// O chao mais alto de `lowest` a `highest`. A quina de um degrau vizinho tambem
    /// segura, pela ponta redonda: e por ela que se passa de um piso ao outro sem salto.
    [[nodiscard]] std::optional<Ground> ground(const Vec3& at, const float lowest, const float highest) const
    {
        std::optional<Ground> found;
        for (const Aabb& box: solids)
        {
            const float top = box.max.y;
            if (top >= lowest && top <= highest && (!found || top > found->tread) && holds(box, at))
            {
                found = Ground{ top, top };
            }
        }
        if (!found || !(step > 0.0f))
        {
            return found;
        }
        for (const Aabb& box: solids)
        {
            const float top = box.max.y;
            const float d2 = aside2(box, at);
            if (top > found->tread && top <= found->tread + step + skin() && d2 < radius * radius)
            {
                const float overTheEdge = top - radius + std::sqrt(radius * radius - d2);
                if (overTheEdge <= highest)
                {
                    found->height = std::max(found->height, overTheEdge);
                }
            }
        }
        return found;
    }

    /// O chao em que os pes estao agora, se estiverem em algum.
    [[nodiscard]] std::optional<Ground> standingOn(const Vec3& at) const
    {
        const auto g = ground(at, feet(at) - step - skin(), feet(at) + skin());
        return g && g->height >= feet(at) - skin() ? g : std::nullopt;
    }

    /// O teto mais baixo entre a cabeca e `rise` acima dela.
    [[nodiscard]] std::optional<float> ceilingWithin(const float rise, const Vec3& at) const
    {
        std::optional<float> best;
        for (const Aabb& box: solids)
        {
            const float bottom = box.min.y;
            if (bottom >= head(at) - skin() && bottom <= head(at) + rise && (!best || bottom < *best) && holds(box, at))
            {
                best = bottom;
            }
        }
        return best;
    }

    /// A pior parede. Na altura das pontas a capsula e mais estreita, e e com essa
    /// largura que ela encosta. O que nao passa de `climbable` nao e parede.
    [[nodiscard]] std::optional<Contact> deepestWall(const Vec3& at, const float climbable = kNothing) const
    {
        const Vec3             p = { axis.x + at.x, 0.0f, axis.z + at.z };
        std::optional<Contact> worst;
        for (const Aabb& box: solids)
        {
            const float gap = std::max({ low + at.y - box.max.y, box.min.y - high - at.y, 0.0f });
            if (gap > radius - skin() || box.max.y <= climbable)
            {
                continue; // passa por baixo dos pes ou por cima da cabeca
            }
            const float   reach = std::sqrt(radius * radius - gap * gap);
            constexpr float kTall = 1e6f; // sem topo: a saida e sempre para o lado
            const auto c = contact(Capsule{ p, p, reach }, Aabb{ { box.min.x, -kTall, box.min.z }, { box.max.x, kTall, box.max.z } });
            if (c && (!worst || c->depth > worst->depth))
            {
                worst = c;
            }
        }
        return worst;
    }

    /// Leva `at` por `by` e sai das paredes. False, sem mexer, se la nao cabe.
    bool move(Vec3& at, const Vec3& by, const float climbable = kNothing) const
    {
        Vec3 next = at + by;
        if (!pushUntilFree(next, radius * 1e-3f, [&](const Vec3& o) { return deepestWall(o, climbable); }))
        {
            return false;
        }
        const Vec3 went = next - at;
        if (went.x * went.x + went.z * went.z > radius * radius * 0.25f)
        {
            return false; // empurrao grande demais para um passo: estaria pulando algo
        }
        at = next;
        return true;
    }

    /// Anda de `from` acompanhando o chao, degrau acima ou abaixo. False, sem mexer, se
    /// ele acaba ou se nao cabe em cima do degrau.
    bool follow(Vec3& at, const Vec3& by, const Ground& from) const
    {
        const float highest = from.tread + step + skin();
        Vec3        next = at;
        if (!move(next, by, highest))
        {
            return false;
        }
        // Uma parede la em cima pode empurrar para o lado, e ali o chao e outro.
        for (int i = 0; i < 3; ++i)
        {
            const auto g = ground(next, feet(at) - step - skin(), highest);
            if (!g)
            {
                return false;
            }
            const Vec3 before = next;
            if (!move(next, { 0.0f, g->height - feet(next), 0.0f }))
            {
                return false;
            }
            if (next.x == before.x && next.z == before.z)
            {
                break;
            }
        }
        at = next;
        return true;
    }
};

} // namespace

Walk walk(const Capsule& capsule, const Vec3& velocity, const float dt, const std::span<const Aabb> solids,
          const float stepHeight)
{
    const Vec3  wanted = velocity * dt;
    const float distance = length(wanted);
    if (!(capsule.radius > 0.0f) || !(dt >= 0.0f) || !std::isfinite(distance))
    {
        return {};
    }

    const Standing body = { capsule.a, std::min(capsule.a.y, capsule.b.y), std::max(capsule.a.y, capsule.b.y),
                            capsule.radius, solids, stepHeight };

    // So quem comeca dentro de algo se mexe aqui, pela saida mais curta.
    Vec3 at = slide(capsule, {}, solids);

    // Passos de um quarto do raio, como no `slide`: nem parede fina escapa, e a queda
    // ve as paredes da altura em que esta.
    const float count = std::max(1.0f, std::ceil(distance / (capsule.radius * 0.25f)));
    const Vec3  step = wanted * (1.0f / count);
    const int   steps = static_cast<int>(std::min(count, kMaxSteps));

    float rising = std::max(step.y, 0.0f);
    bool  bumped = false;
    bool  held = false; // o ultimo passo para baixo nao coube
    for (int i = 0; i < steps; ++i)
    {
        const Vec3 aside = { step.x, 0.0f, step.z };
        if (stepHeight > 0.0f && velocity.y <= 0.0f)
        {
            const auto on = body.standingOn(at);
            if (on && body.follow(at, aside, *on))
            {
                held = true;
                continue;
            }
        }
        body.move(at, aside);

        if (step.y < 0.0f)
        {
            // Descer alarga o corpo na altura das quinas ao lado: ate o chao tambem se
            // vai pelo `move`. Nao caber e estar entalado entre elas, e elas seguram.
            const float feet = body.feet(at);
            const auto  floor = body.ground(at, feet + step.y - stepHeight, feet + body.skin());
            const bool  lands = floor && floor->height >= feet + step.y;
            const float down = lands ? floor->height - feet : step.y;
            held = !body.move(at, { 0.0f, down, 0.0f }) || (lands && body.standingOn(at));
        }
        else if (rising > 0.0f)
        {
            const auto ceiling = body.ceilingWithin(rising, at);
            const float up = ceiling ? *ceiling - body.head(at) : rising;
            if (!body.move(at, { 0.0f, up, 0.0f }) || ceiling)
            {
                bumped = true;
                rising = 0.0f;
            }
        }
    }

    const bool grounded = velocity.y <= 0.0f && (held || body.standingOn(at));
    return { at, grounded || bumped ? 0.0f : velocity.y, grounded };
}

float stepLag(const float lag, const float climbed, const float dt, const float sharpness)
{
    return (lag - climbed) * std::exp(-sharpness * dt);
}

} // namespace cengine::collision3d
