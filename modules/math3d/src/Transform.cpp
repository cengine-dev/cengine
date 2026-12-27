#include <cengine/math3d/Transform.hpp>

namespace cengine::math3d {

Mat4 matrix(const Transform& t)
{
    // Cada coluna e um eixo do objeto, ja girado e esticado.
    const Vec3 x = rotate(t.rotation, { t.scale.x, 0.0f, 0.0f });
    const Vec3 y = rotate(t.rotation, { 0.0f, t.scale.y, 0.0f });
    const Vec3 z = rotate(t.rotation, { 0.0f, 0.0f, t.scale.z });

    return { { x.x, x.y, x.z, 0.0f,
               y.x, y.y, y.z, 0.0f,
               z.x, z.y, z.z, 0.0f,
               t.position.x, t.position.y, t.position.z, 1.0f } };
}

Mat4 attach(const Mat4& parentWorld, const Transform& local)
{
    return multiply(parentWorld, matrix(local));
}

Vec3 position(const Mat4& world)
{
    return { world.m[12], world.m[13], world.m[14] };
}

} // namespace cengine::math3d
