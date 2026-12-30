#pragma once

#include <cengine/collision3d/Contact.hpp>

#include <algorithm>
#include <cmath>

// Interno: segmentos e pontos que arrastam um raio, para os contatos.

namespace cengine::collision3d {

inline constexpr float kTiny = 1e-6f;

/// Os pontos mais proximos entre os segmentos p1-q1 e p2-q2 (Ericson,
/// *Real-Time Collision Detection*, 5.1.9). Segmento de comprimento zero vale.
inline void closestPoints(const Vec3& p1, const Vec3& q1, const Vec3& p2, const Vec3& q2, Vec3& c1, Vec3& c2)
{
    const Vec3  d1 = q1 - p1;
    const Vec3  d2 = q2 - p2;
    const Vec3  r = p1 - p2;
    const float a = dot(d1, d1);
    const float e = dot(d2, d2);
    const float f = dot(d2, r);

    float s = 0.0f;
    float t = 0.0f;
    if (a > kTiny * kTiny)
    {
        const float c = dot(d1, r);
        if (e <= kTiny * kTiny)
        {
            s = std::clamp(-c / a, 0.0f, 1.0f);
        }
        else
        {
            const float b = dot(d1, d2);
            const float denom = a * e - b * b;
            if (denom > kTiny * a * e) // zero = paralelos: qualquer `s` serve
            {
                s = std::clamp((b * f - c * e) / denom, 0.0f, 1.0f);
            }
            t = (b * s + f) / e;
            if (t < 0.0f || t > 1.0f)
            {
                t = std::clamp(t, 0.0f, 1.0f);
                s = std::clamp((b * t - c) / a, 0.0f, 1.0f);
            }
        }
    }
    else if (e > kTiny * kTiny)
    {
        t = std::clamp(f / e, 0.0f, 1.0f);
    }
    c1 = p1 + d1 * s;
    c2 = p2 + d2 * t;
}

/// Contato entre dois pontos que arrastam um raio. `fallback` e a normal quando
/// eles coincidem.
inline std::optional<Contact> betweenPoints(const Vec3& p, const Vec3& q, const float reach, const Vec3& fallback)
{
    const Vec3  delta = p - q;
    const float d2 = dot(delta, delta);
    if (d2 > reach * reach)
    {
        return std::nullopt;
    }
    const float d = std::sqrt(d2);
    if (d <= kTiny)
    {
        return Contact{ fallback, reach };
    }
    return Contact{ delta * (1.0f / d), reach - d };
}

} // namespace cengine::collision3d
