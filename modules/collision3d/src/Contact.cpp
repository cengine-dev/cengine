#include <cengine/collision3d/Contact.hpp>

#include "Segments.hpp"
#include "Turned.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace cengine::collision3d {
namespace {

using namespace math3d;

/// Algum vetor unitario perpendicular a `v`.
Vec3 perpendicularTo(const Vec3& v)
{
    // Para um eixo em pe (personagem), sai uma direcao horizontal.
    const Vec3 side = cross(v, { 0.0f, 0.0f, 1.0f });
    if (dot(side, side) > kTiny * dot(v, v))
    {
        return normalized(side);
    }
    return { 1.0f, 0.0f, 0.0f };
}

/// O ponto do segmento a-b mais proximo da caixa.
///
/// A distancia ao quadrado ao longo do segmento e uma funcao convexa, feita de
/// parabolas emendadas onde o segmento cruza o plano de uma face. A derivada so
/// cresce, entao basta achar entre quais emendas ela passa por zero — e ali ela e
/// uma reta. Nao ha iteracao nem tolerancia.
Vec3 closestOnSegment(const Vec3& a, const Vec3& b, const Aabb& box)
{
    const std::array<float, 3> from = { a.x, a.y, a.z };
    const std::array<float, 3> dir = { b.x - a.x, b.y - a.y, b.z - a.z };
    const std::array<float, 3> low = { box.min.x, box.min.y, box.min.z };
    const std::array<float, 3> high = { box.max.x, box.max.y, box.max.z };

    const auto slope = [&](const float t) {
        float sum = 0.0f;
        for (std::size_t i = 0; i < 3; ++i)
        {
            const float p = from[i] + dir[i] * t;
            sum += dir[i] * (p - std::clamp(p, low[i], high[i]));
        }
        return sum;
    };

    // As vagas que sobram valem 1, o fim do trecho: ordenadas, ficam depois das usadas.
    std::array<float, 8> knots = { 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
    std::size_t          count = 2;
    for (std::size_t i = 0; i < 3; ++i)
    {
        if (std::fabs(dir[i]) > kTiny)
        {
            for (const float side: { low[i], high[i] })
            {
                const float t = (side - from[i]) / dir[i];
                if (t > 0.0f && t < 1.0f)
                {
                    knots[count++] = t;
                }
            }
        }
    }
    std::sort(knots.begin(), knots.end());

    // Com um trecho inteiro a mesma distancia (capsula em pe ao lado de uma
    // parede), vale o comeco dele.
    float t = 1.0f;
    for (std::size_t i = 0; i < count; ++i)
    {
        const float s1 = slope(knots[i]);
        if (s1 >= -kTiny * kTiny)
        {
            t = knots[i];
            if (i > 0)
            {
                const float s0 = slope(knots[i - 1]);
                t = knots[i - 1] + (knots[i] - knots[i - 1]) * std::clamp(-s0 / (s1 - s0), 0.0f, 1.0f);
            }
            break;
        }
    }
    return a + (b - a) * t;
}

} // namespace

std::optional<Contact> contact(const Capsule& a, const Capsule& b)
{
    Vec3 pa;
    Vec3 pb;
    closestPoints(a.a, a.b, b.a, b.b, pa, pb);

    // Eixos que se cruzam separam-se na direcao perpendicular aos dois. Se forem
    // paralelos, qualquer lado do eixo serve.
    const Vec3 axisA = a.b - a.a;
    const Vec3 axisB = b.b - b.a;
    const Vec3 both = cross(axisA, axisB);
    const Vec3 fallback = dot(both, both) > kTiny * dot(axisA, axisA) * dot(axisB, axisB)
                              ? normalized(both)
                              : perpendicularTo(dot(axisA, axisA) > dot(axisB, axisB) ? axisA : axisB);
    return betweenPoints(pa, pb, a.radius + b.radius, fallback);
}

std::optional<Contact> contact(const Capsule& capsule, const Aabb& box)
{
    const Vec3 onAxis = closestOnSegment(capsule.a, capsule.b, box);
    const Vec3 onBox = { std::clamp(onAxis.x, box.min.x, box.max.x), std::clamp(onAxis.y, box.min.y, box.max.y),
                         std::clamp(onAxis.z, box.min.z, box.max.z) };
    const Vec3 delta = onAxis - onBox;
    if (dot(delta, delta) > kTiny * kTiny)
    {
        return betweenPoints(onAxis, onBox, capsule.radius, {});
    }

    // O eixo entrou na caixa: nao ha ponto mais proximo. Sai pela face que pede o
    // menor empurrao, contando a capsula inteira.
    const Vec3 low = { std::min(capsule.a.x, capsule.b.x), std::min(capsule.a.y, capsule.b.y),
                       std::min(capsule.a.z, capsule.b.z) };
    const Vec3 high = { std::max(capsule.a.x, capsule.b.x), std::max(capsule.a.y, capsule.b.y),
                        std::max(capsule.a.z, capsule.b.z) };
    const std::array<Contact, 6> exits = { {
        { { 1.0f, 0.0f, 0.0f }, box.max.x - low.x },
        { { -1.0f, 0.0f, 0.0f }, high.x - box.min.x },
        { { 0.0f, 0.0f, 1.0f }, box.max.z - low.z },
        { { 0.0f, 0.0f, -1.0f }, high.z - box.min.z },
        { { 0.0f, 1.0f, 0.0f }, box.max.y - low.y },
        { { 0.0f, -1.0f, 0.0f }, high.y - box.min.y },
    } };
    Contact best = *std::min_element(exits.begin(), exits.end(),
                                     [](const Contact& a, const Contact& b) { return a.depth < b.depth; });
    best.depth += capsule.radius;
    return best;
}

std::optional<Contact> contact(const Capsule& capsule, const Obb& box)
{
    const Inside inside(box);
    auto         c = contact(inside.capsule(capsule), inside.box());
    if (c)
    {
        c->normal = inside.directionOut(c->normal);
    }
    return c;
}

} // namespace cengine::collision3d
