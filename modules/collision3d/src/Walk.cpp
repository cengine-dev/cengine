#include <cengine/collision3d/Walk.hpp>

#include <cengine/collision3d/Slide.hpp>

#include <cengine/collision3d/Sweep.hpp>

#include "Footing.hpp"
#include "Nearby.hpp"
#include "PushOut.hpp"
#include "Turned.hpp"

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
    Nearby&               nearby; ///< os blocos em volta
    const Terrain*        terrain; ///< nulo, se nao ha
    float                 step;    ///< ate quanto um degrau se sobe andando
    float                 upright; ///< o `y` da normal do chao mais inclinado em que se anda
    float                 slope;   ///< quanto uma rampa pode subir ou descer num passo

    /// Ha chao inclinado neste mundo?
    [[nodiscard]] bool hilly() const { return nearby.hilly(); }

    /// Os blocos que o corpo pode tocar estando ali.
    [[nodiscard]] const Solids& around(const Vec3& at) const { return nearby.at(axis.x + at.x, axis.z + at.z, radius * 1.01f); }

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
        bool  smooth = false; ///< de rampa: a altura muda aos poucos
    };

    /// Quanto a rampa alcanca alem do degrau.
    [[nodiscard]] float margin() const { return hilly() ? std::max(0.0f, slope - step) : 0.0f; }

    /// Longe demais, visto de cima, para tocar.
    [[nodiscard]] bool farFrom(const Obb& box, const Vec3& at) const
    {
        const Vec3  d = box.center - axis - at;
        const float reach = length(box.half) + radius;
        return d.x * d.x + d.z * d.z > reach * reach;
    }

    /// `onBox` e de uma face em que se anda, ou da borda dela?
    [[nodiscard]] bool onFloorFace(const Obb& box, const Vec3& onBox) const
    {
        const Inside inside(box);
        const Vec3   p = inside.point(onBox);
        const auto   face = [&](const float along, const float half, const Vec3& out) {
            return std::fabs(along) >= half - skin() && inside.directionOut(along < 0.0f ? -out : out).y >= upright;
        };
        return face(p.x, box.half.x, { 1.0f, 0.0f, 0.0f }) || face(p.y, box.half.y, { 0.0f, 1.0f, 0.0f }) ||
               face(p.z, box.half.z, { 0.0f, 0.0f, 1.0f });
    }

    /// Onde uma ponta do corpo, com o centro em `from`, encosta indo `distance` para cima ou
    /// para baixo. Ja encostada de lado numa parede, nao e aqui que ela para.
    [[nodiscard]] std::optional<RayHit> vertically(const Obb& box, const Vec3& from, const float up, const float distance) const
    {
        auto hit = sweep(Ray{ from, { 0.0f, up, 0.0f }, distance }, radius, box);
        if (hit && hit->distance <= 0.0f)
        {
            const auto c = contact(Capsule{ from, from, radius }, box);
            if (!c || c->depth > skin() || c->normal.y * up >= 0.0f)
            {
                return std::nullopt;
            }
            hit->normal = c->normal;
            hit->point = from - c->normal * radius;
        }
        return hit;
    }

    /// O chao mais alto de `lowest` a `highest`. A quina de um degrau vizinho tambem
    /// segura, pela ponta redonda: e por ela que se passa de um piso ao outro sem salto.
    [[nodiscard]] std::optional<Ground> ground(const Vec3& at, const float lowest, const float highest) const
    {
        std::optional<Ground> found;
        for (const Aabb& box: around(at).boxes)
        {
            const float top = box.max.y;
            if (top >= lowest && top <= highest && (!found || top > found->tread) && holds(box, at))
            {
                found = Ground{ top, top };
            }
        }
        if (hilly())
        {
            onSlopes(found, at, lowest, highest);
        }
        if (!found || !(step > 0.0f))
        {
            return found;
        }
        for (const Aabb& box: around(at).boxes)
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

    /// Junta a `found` os blocos girados e o terreno. Eles apoiam a ponta redonda, e nao o miolo: e o que
    /// da uma altura sem salto do pe ao topo da rampa.
    void onSlopes(std::optional<Ground>& found, const Vec3& at, const float lowest, const float highest) const
    {
        std::optional<float> firm =
            terrain ? restingFeet(*terrain, axis.x + at.x, axis.z + at.z, radius, upright, lowest - margin(), highest + margin())
                    : std::nullopt;
        float                edge = kNothing; // a quina de um degrau, que so segura quem ja tem chao
        float                edgeTop = 0.0f;
        for (const Obb& box: around(at).turned)
        {
            if (farFrom(box, at))
            {
                continue;
            }
            const float top = highest + margin();
            const auto  hit = vertically(box, { axis.x + at.x, top + radius, axis.z + at.z }, -1.0f, top - lowest + margin());
            if (!hit)
            {
                continue;
            }
            const float height = top - hit->distance;
            if (hit->normal.y >= upright)
            {
                firm = std::max(firm.value_or(height), height);
            }
            else if (height > edge && height <= highest && onFloorFace(box, hit->point))
            {
                edge = height;
                edgeTop = hit->point.y;
            }
        }
        if (firm || !found)
        {
            // Quem chega a uma caixa reta pela rampa rola pela quina dela, em vez de ja estar em
            // cima com o miolo: senao haveria um tranco no topo de toda rampa.
            std::optional<float> corner;
            for (const Aabb& box: around(at).boxes)
            {
                const float d2 = aside2(box, at);
                const float over = std::sqrt(std::max(0.0f, radius * radius - d2));
                const float height = box.max.y - radius + over;
                // Sem rampa sob os pes, so ate onde o miolo tambem apoiaria. E onde ela deixa quem
                // sai dela: na quina, com o topo da caixa um pouco acima dos pes.
                const float least = firm ? upright : std::sqrt(0.75f);
                if (over >= radius * least && height >= lowest - margin() && height <= highest + margin())
                {
                    corner = std::max(corner.value_or(height), height);
                }
            }
            if (corner)
            {
                firm = std::max(firm.value_or(*corner), *corner);
            }
        }
        if (firm)
        {
            found = Ground{ *firm, *firm, true };
        }
        if (found && step > 0.0f && edge > found->height && edgeTop <= found->tread + step + skin())
        {
            found->height = edge;
            found->smooth = false;
        }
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
        for (const Aabb& box: around(at).boxes)
        {
            const float bottom = box.min.y;
            if (bottom >= head(at) - skin() && bottom <= head(at) + rise && (!best || bottom < *best) && holds(box, at))
            {
                best = bottom;
            }
        }
        for (const Obb& box: around(at).turned)
        {
            if (farFrom(box, at))
            {
                continue;
            }
            // Um teto inclinado empurra para o lado, como parede.
            const auto hit = vertically(box, { axis.x + at.x, high + at.y, axis.z + at.z }, 1.0f, rise);
            if (hit && hit->normal.y <= -upright && (!best || head(at) + hit->distance < *best))
            {
                best = head(at) + hit->distance;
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
        if (terrain)
        {
            const Vec3 foot = Vec3{ axis.x, low, axis.z } + at;
            worst = steepest(*terrain, { foot, { foot.x, high + at.y, foot.z }, radius }, upright, skin(), climbable == kNothing);
            if (worst)
            {
                worst = flattened(*worst);
            }
        }
        for (const Aabb& box: around(at).boxes)
        {
            const float gap = std::max({ low + at.y - box.max.y, box.min.y - high - at.y, 0.0f });
            if (gap > radius - skin() || box.max.y <= climbable)
            {
                continue; // passa por baixo dos pes ou por cima da cabeca
            }
            const float above = low + at.y - box.max.y;
            if (hilly() && climbable > kNothing && above > 0.0f &&
                above * above >= upright * upright * (above * above + aside2(box, at)))
            {
                continue; // vindo de uma rampa, rola-se por cima da quina. Se nao for o caso, o `follow` desfaz
            }
            const float   reach = std::sqrt(radius * radius - gap * gap);
            constexpr float kTall = 1e6f; // sem topo: a saida e sempre para o lado
            const auto c = contact(Capsule{ p, p, reach }, Aabb{ { box.min.x, -kTall, box.min.z }, { box.max.x, kTall, box.max.z } });
            if (c && (!worst || c->depth > worst->depth))
            {
                worst = c;
            }
        }
        for (const Obb& box: around(at).turned)
        {
            const auto c = farFrom(box, at) ? std::nullopt : sideways(box, at, climbable);
            if (c && (!worst || c->depth > worst->depth))
            {
                worst = c;
            }
        }
        return worst;
    }

    /// Quanto andar **de lado** para sair do bloco, se ele barra. O que e chao, ou degrau que
    /// nao passa de `climbable`, nao barra quem esta subindo.
    [[nodiscard]] std::optional<Contact> sideways(const Obb& box, const Vec3& at, const float climbable) const
    {
        const Vec3 foot = Vec3{ axis.x, low, axis.z } + at;
        const auto c = contact(Capsule{ foot, { foot.x, high + at.y, foot.z }, radius }, box);
        if (!c || (c->normal.y >= upright && (c->depth <= skin() || climbable > kNothing)))
        {
            return std::nullopt;
        }
        if (climbable > kNothing && c->normal.y > 0.0f)
        {
            const Vec3 onBox = foot - c->normal * (radius - c->depth);
            if (onBox.y <= climbable && onFloorFace(box, onBox))
            {
                return std::nullopt;
            }
        }
        return flattened(*c);
    }

    /// A mesma saida, so que de lado. Por uma face quase deitada ela e longa demais, e o `move`
    /// recusa: e teto.
    [[nodiscard]] static Contact flattened(const Contact& c)
    {
        const float flat = std::hypot(c.normal.x, c.normal.z);
        const Vec3  out = flat > 1e-4f ? Vec3{ c.normal.x / flat, 0.0f, c.normal.z / flat } : Vec3{ 1.0f, 0.0f, 0.0f };
        return { out, c.depth / std::max(flat, 0.01f) };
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
    /// ele acaba ou se nao cabe em cima do degrau. Soma a `stepped` o que subiu por degraus.
    bool follow(Vec3& at, const Vec3& by, const Ground& from, float& stepped) const
    {
        const float highest = from.tread + step + skin();
        Vec3        next = at;
        bool        smooth = false;
        if (!move(next, by, highest))
        {
            return false;
        }
        // Uma parede la em cima pode empurrar para o lado, e ali o chao e outro. Rente a uma face
        // ingreme do terreno, cada empurrao o acha um pouco mais baixo: leva mais vezes.
        const int tries = terrain ? 16 : 3;
        for (int i = 0; i < tries; ++i)
        {
            const auto g = ground(next, feet(at) - step - skin(), highest);
            if (!g)
            {
                return false;
            }
            smooth = g->smooth;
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
        // Numa rampa tambem ha degraus: o que muda mais que ela e um.
        const float rose = next.y - at.y;
        stepped += smooth && std::fabs(rose) <= slope + skin() ? 0.0f : rose;
        at = next;
        return true;
    }
};

} // namespace

Walk walk(const Capsule& capsule, const Vec3& velocity, const float dt, const Solids& solids, const float stepHeight,
          const float maxSlope)
{
    const Vec3  wanted = velocity * dt;
    const float distance = length(wanted);
    if (!(capsule.radius > 0.0f) || !(dt >= 0.0f) || !std::isfinite(distance))
    {
        return {};
    }

    Nearby nearby(solids, std::min(std::hypot(wanted.x, wanted.z), 4.0f) + capsule.radius);

    // So quem comeca dentro de algo se mexe aqui, pela saida mais curta.
    Vec3 at = slide(capsule, {}, solids);

    // Passos de um quarto do raio, como no `slide`: nem parede fina escapa, e a queda
    // ve as paredes da altura em que esta.
    const float count = std::max(1.0f, std::ceil(distance / (capsule.radius * 0.25f)));
    const Vec3  step = wanted * (1.0f / count);
    const int   steps = static_cast<int>(std::min(count, kMaxSteps));

    // Perto de 90 graus nao ha mais diferenca entre chao e parede. E um fio a mais no limite,
    // para a rampa de exatamente `maxSlope` nao depender do arredondamento.
    const float    limit = std::clamp(maxSlope, 0.0f, 1.4f);
    const Standing body = { .axis = capsule.a,
                            .low = std::min(capsule.a.y, capsule.b.y),
                            .high = std::max(capsule.a.y, capsule.b.y),
                            .radius = capsule.radius,
                            .nearby = nearby,
                            .terrain = solids.terrain.empty() ? nullptr : &solids.terrain,
                            .step = stepHeight,
                            .upright = std::cos(limit) - 1e-3f,
                            .slope = std::hypot(step.x, step.z) * std::tan(limit) * 1.01f };

    float rising = std::max(step.y, 0.0f);
    float stepped = 0.0f;
    bool  bumped = false;
    bool  held = false; // o ultimo passo para baixo nao coube
    for (int i = 0; i < steps; ++i)
    {
        const Vec3 aside = { step.x, 0.0f, step.z };
        if ((stepHeight > 0.0f || body.hilly()) && velocity.y <= 0.0f)
        {
            const auto on = body.standingOn(at);
            if (on && body.follow(at, aside, *on, stepped))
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
    return { at, grounded || bumped ? 0.0f : velocity.y, grounded, stepped };
}

float stepLag(const float lag, const float climbed, const float dt, const float sharpness)
{
    return (lag - climbed) * std::exp(-sharpness * dt);
}

} // namespace cengine::collision3d
