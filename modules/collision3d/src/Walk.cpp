#include <cengine/collision3d/Walk.hpp>

#include <cengine/collision3d/Slide.hpp>

#include "PushOut.hpp"

#include <algorithm>
#include <cmath>
#include <optional>

namespace cengine::collision3d {
namespace {

using namespace math3d;

/// O mesmo teto do `slide`.
constexpr float kMaxSteps = 100000.0f;

/// O corpo em pe, e as caixas em volta. A forma e a da capsula; o que muda em relacao
/// ao `slide` e a direcao das respostas: parede so de lado, chao e teto so na vertical.
struct Standing
{
    Vec3                  axis; ///< a altura nao conta
    float                 low;  ///< o centro da ponta de baixo
    float                 high; ///< o da de cima
    float                 radius;
    std::span<const Aabb> solids;

    /// Folga em que os pes ja contam como no chao, e que absorve arredondamento.
    [[nodiscard]] float skin() const { return radius * 0.01f; }
    [[nodiscard]] float feet(const Vec3& at) const { return low + at.y - radius; }
    [[nodiscard]] float head(const Vec3& at) const { return high + at.y + radius; }

    /// A caixa esta sob (ou sobre) o miolo do corpo? E o miolo que apoia: com a capsula
    /// inteira, o corpo pararia no ar ao lado da beirada.
    [[nodiscard]] bool holds(const Aabb& box, const Vec3& at) const
    {
        const Vec3  p = axis + at;
        const float dx = p.x - std::clamp(p.x, box.min.x, box.max.x);
        const float dz = p.z - std::clamp(p.z, box.min.z, box.max.z);
        return dx * dx + dz * dz <= radius * radius * 0.25f;
    }

    /// O chao mais alto entre os pes e `drop` abaixo deles.
    [[nodiscard]] std::optional<float> floorWithin(const float drop, const Vec3& at) const
    {
        std::optional<float> best;
        for (const Aabb& box: solids)
        {
            const float top = box.max.y;
            if (top <= feet(at) + skin() && top >= feet(at) - drop && (!best || top > *best) && holds(box, at))
            {
                best = top;
            }
        }
        return best;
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
    /// largura que ela encosta.
    [[nodiscard]] std::optional<Contact> deepestWall(const Vec3& at) const
    {
        const Vec3             p = { axis.x + at.x, 0.0f, axis.z + at.z };
        std::optional<Contact> worst;
        for (const Aabb& box: solids)
        {
            const float gap = std::max({ low + at.y - box.max.y, box.min.y - high - at.y, 0.0f });
            if (gap > radius - skin())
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

    /// Leva `at` por `step` e sai das paredes. False, sem mexer, se la nao cabe.
    bool move(Vec3& at, const Vec3& step) const
    {
        Vec3 next = at + step;
        if (!pushUntilFree(next, radius * 1e-3f, [this](const Vec3& o) { return deepestWall(o); }))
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
};

} // namespace

Walk walk(const Capsule& capsule, const Vec3& velocity, const float dt, const std::span<const Aabb> solids)
{
    const Vec3  wanted = velocity * dt;
    const float distance = length(wanted);
    if (!(capsule.radius > 0.0f) || !(dt >= 0.0f) || !std::isfinite(distance))
    {
        return {};
    }

    const Standing body = { capsule.a, std::min(capsule.a.y, capsule.b.y), std::max(capsule.a.y, capsule.b.y),
                            capsule.radius, solids };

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
        body.move(at, { step.x, 0.0f, step.z });

        if (step.y < 0.0f)
        {
            // Descer alarga o corpo na altura das quinas ao lado: ate o chao tambem se
            // vai pelo `move`. Nao caber e estar entalado entre elas, e elas seguram.
            const auto  floor = body.floorWithin(-step.y, at);
            const float down = floor ? *floor - body.feet(at) : step.y;
            held = !body.move(at, { 0.0f, down, 0.0f }) || (floor && body.floorWithin(body.skin(), at));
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

    const bool grounded = velocity.y <= 0.0f && (held || body.floorWithin(body.skin(), at));
    return { at, grounded || bumped ? 0.0f : velocity.y, grounded };
}

} // namespace cengine::collision3d
