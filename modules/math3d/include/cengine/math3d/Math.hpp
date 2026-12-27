#pragma once

// cengine::math3d — o vocabulario 3D que os modulos da engine compartilham.
//
// **EXPERIMENTAL** (ADR 0004): pode mudar entre versoes 0.x ate a arena usar.
//
// Nao e uma biblioteca de algebra linear. Tem o que camera, mundo e colisao
// usam, e cresce so quando um deles precisar.
//
// ## A convencao, a mesma da `camera3d`
//
// Mundo **+Y para cima, destro** (glTF). Angulos em **radianos**, e rotacao
// positiva pela regra da mao direita: girar +90 graus em torno de +Y leva +Z
// para +X.

namespace cengine::math3d {

/// Ponto ou vetor 3D.
struct Vec3
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

[[nodiscard]] constexpr Vec3 operator+(const Vec3& a, const Vec3& b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
[[nodiscard]] constexpr Vec3 operator-(const Vec3& a, const Vec3& b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
[[nodiscard]] constexpr Vec3 operator-(const Vec3& v) { return { -v.x, -v.y, -v.z }; }
[[nodiscard]] constexpr Vec3 operator*(const Vec3& v, const float s) { return { v.x * s, v.y * s, v.z * s }; }
[[nodiscard]] constexpr Vec3 operator*(const float s, const Vec3& v) { return v * s; }

[[nodiscard]] constexpr float dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
[[nodiscard]] constexpr Vec3  cross(const Vec3& a, const Vec3& b)
{
    return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
}
[[nodiscard]] float length(const Vec3& v);

/// Mesma direcao, comprimento 1. **O vetor zero devolve zero**: ele nao tem
/// direcao, e inventar uma esconderia o erro de quem chamou.
[[nodiscard]] Vec3 normalized(const Vec3& v);

/// Uma rotacao, como quaternio unitario. O valor padrao nao gira nada.
struct Quat
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 1.0f;
};

/// Gira `radians` em torno de `axis`, que nao precisa ser unitario. Eixo zero
/// devolve a rotacao nula.
[[nodiscard]] Quat fromAxisAngle(const Vec3& axis, float radians);

/// Compoe: `a * b` aplica **`b` primeiro** e `a` depois, como nas matrizes.
/// O resultado volta normalizado, para nao derivar ao acumular quadro a quadro.
[[nodiscard]] Quat operator*(const Quat& a, const Quat& b);

[[nodiscard]] Vec3 rotate(const Quat& rotation, const Vec3& v);

/// Matriz 4x4 em **coluna-maior**: `m[coluna * 4 + linha]`.
///
/// E o formato do glTF e do The-Forge: quem desenha copia os 16 floats sem
/// transpor, que e onde se erra.
struct Mat4
{
    float m[16] = {};

    [[nodiscard]] static Mat4 identity();
};

/// Produto: `multiply(a, b)` aplica **`b` primeiro**.
[[nodiscard]] Mat4 multiply(const Mat4& a, const Mat4& b);

/// Leva um PONTO pela matriz (a translacao conta). Supoe matriz de objeto, sem
/// perspectiva: nao ha divisao por `w`.
[[nodiscard]] Vec3 transformPoint(const Mat4& m, const Vec3& point);

/// Leva uma DIRECAO pela matriz (a translacao nao conta).
[[nodiscard]] Vec3 transformDirection(const Mat4& m, const Vec3& direction);

} // namespace cengine::math3d
