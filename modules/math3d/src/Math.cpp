#include <cengine/math3d/Math.hpp>

#include <cmath>

namespace cengine::math3d {

float length(const Vec3& v)
{
    return std::sqrt(dot(v, v));
}

Vec3 normalized(const Vec3& v)
{
    const float len = length(v);
    if (len <= 1e-8f)
    {
        return {};
    }
    return { v.x / len, v.y / len, v.z / len };
}

Quat fromAxisAngle(const Vec3& axis, const float radians)
{
    const Vec3 n = normalized(axis);
    if (dot(n, n) == 0.0f)
    {
        return {};
    }
    const float s = std::sin(radians * 0.5f);
    return { n.x * s, n.y * s, n.z * s, std::cos(radians * 0.5f) };
}

Quat operator*(const Quat& a, const Quat& b)
{
    const Quat q = { a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
                     a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                     a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
                     a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z };
    const float len = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (len <= 1e-8f)
    {
        return {};
    }
    return { q.x / len, q.y / len, q.z / len, q.w / len };
}

Vec3 rotate(const Quat& rotation, const Vec3& v)
{
    const Vec3 u = { rotation.x, rotation.y, rotation.z };
    const Vec3 t = 2.0f * cross(u, v);
    return v + rotation.w * t + cross(u, t);
}

Mat4 Mat4::identity()
{
    Mat4 r;
    r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
    return r;
}

Mat4 multiply(const Mat4& a, const Mat4& b)
{
    Mat4 r;
    for (int col = 0; col < 4; ++col)
    {
        for (int row = 0; row < 4; ++row)
        {
            float sum = 0.0f;
            for (int k = 0; k < 4; ++k)
            {
                sum += a.m[k * 4 + row] * b.m[col * 4 + k];
            }
            r.m[col * 4 + row] = sum;
        }
    }
    return r;
}

Vec3 transformDirection(const Mat4& m, const Vec3& d)
{
    return { m.m[0] * d.x + m.m[4] * d.y + m.m[8] * d.z, m.m[1] * d.x + m.m[5] * d.y + m.m[9] * d.z,
             m.m[2] * d.x + m.m[6] * d.y + m.m[10] * d.z };
}

Vec3 transformPoint(const Mat4& m, const Vec3& point)
{
    return transformDirection(m, point) + Vec3{ m.m[12], m.m[13], m.m[14] };
}

} // namespace cengine::math3d
