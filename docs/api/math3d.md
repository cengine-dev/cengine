# math3d

Gerado por `tools/api.js` da cengine: não edite. Só as assinaturas; o porquê e os casos de borda estão no cabeçalho.

## modules/math3d/include/cengine/math3d/Bounds.hpp

```cpp
/// Uma esfera em volta de alguma coisa.
struct Sphere {
    Vec3 center = {};
    float radius = -1.0f;
};
/// Uma esfera com todos os pontos dentro.
Sphere enclosing(std::span<const Vec3> points);
/// Uma esfera com as outras dentro.
Sphere enclosing(std::span<const Sphere> spheres);
/// A esfera levada pela matriz.
Sphere transformed(const Mat4& matrix, const Sphere& sphere);
/// O que uma camera enxerga: o lado de dentro de seis planos.
struct Frustum {
    /// `dot(normal, p) + offset` e a distancia ate o plano, positiva do lado de dentro.
    struct Plane {
        Vec3 normal = {};
        float offset = 0.0f;
    };
    /// Esquerda, direita, baixo, cima, perto e longe.
    std::array<Plane, 6> planes = {};
};
/// Os planos de uma `projecao * vista`, com a profundidade de 0 a 1.
Frustum frustumOf(const Mat4& viewProj);
/// Sem o plano de perto.
Frustum openTowardViewer(Frustum frustum);
/// A esfera aparece, nem que seja em parte?
bool touches(const Frustum& frustum, const Sphere& sphere);
```

## modules/math3d/include/cengine/math3d/Limb.hpp

Uma perna, ou um braco, que alcanca um ponto: dois ossos e uma dobra no meio.

```cpp
const LimbBend b = bend(quadril, joelho, tornozelo, alvo, frente);
// gire a coxa por `b.upper` em volta do quadril, com tudo o que sai dela, e depois
// a canela por `b.lower` em volta de onde o joelho foi parar
```

Quem tem os ossos e o jogo, ou a plataforma: aqui so entram pontos e saem giros.

```cpp
/// Os giros que levam a ponta ao alvo, no espaco em que os pontos vieram.
struct LimbBend {
    Quat upper = {}; // do osso de cima, em volta da raiz.
    Quat lower = {}; // do osso de baixo, **depois** do `upper`, em volta da dobra ja no lugar novo
    Vec3 mid = {}; // onde a dobra foi parar
    Vec3 end = {}; // onde a ponta foi parar.
    bool reached = false;
};
/// Dobra o membro `root`-`mid`-`end` para a ponta chegar a `target`.
LimbBend bend(const Vec3& root, const Vec3& mid, const Vec3& end, const Vec3& target, const Vec3& toward);
```

## modules/math3d/include/cengine/math3d/Math.hpp

cengine::math3d — o vocabulario 3D que os modulos da engine compartilham.

Nao e uma biblioteca de algebra linear. Tem o que camera, mundo e colisao
usam, e cresce so quando um deles precisar.

```cpp
/// Ponto ou vetor 3D.
struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};
constexpr Vec3 operator+(const Vec3& a, const Vec3& b);
constexpr Vec3 operator-(const Vec3& a, const Vec3& b);
constexpr Vec3 operator-(const Vec3& v);
constexpr Vec3 operator*(const Vec3& v, const float s);
constexpr Vec3 operator*(const float s, const Vec3& v);
constexpr float dot(const Vec3& a, const Vec3& b);
constexpr Vec3 cross(const Vec3& a, const Vec3& b);
float length(const Vec3& v);
/// Mesma direcao, comprimento 1.
Vec3 normalized(const Vec3& v);
/// Uma rotacao, como quaternio unitario.
struct Quat {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 1.0f;
};
/// Gira `radians` em torno de `axis`, que nao precisa ser unitario.
Quat fromAxisAngle(const Vec3& axis, float radians);
/// O menor giro que leva a direcao `from` a `to`, de qualquer comprimento: deitar uma flecha, encostar um disco num morro.
Quat fromTo(const Vec3& from, const Vec3& to);
/// O giro que desfaz este.
constexpr Quat inverse(const Quat& q);
/// Compoe.
Quat operator*(const Quat& a, const Quat& b);
Vec3 rotate(const Quat& rotation, const Vec3& v);
/// Matriz 4x4 em **coluna-maior**.
struct Mat4 {
    float m[16] = {};
    static Mat4 identity();
};
/// Produto.
Mat4 multiply(const Mat4& a, const Mat4& b);
/// A matriz que desfaz esta.
std::optional<Mat4> inverse(const Mat4& matrix);
```

## modules/math3d/include/cengine/math3d/Transform.hpp

A pose de um objeto no mundo, e como prender um objeto a outro.

```cpp
/// Posicao, rotacao e escala.
struct Transform {
    Vec3 position = {};
    Quat rotation = {};
    Vec3 scale = { 1.0f, 1.0f, 1.0f };
};
/// A matriz do objeto: escala, depois gira, depois move.
Mat4 matrix(const Transform& transform);
/// A matriz de mundo de um filho preso a um pai.
Mat4 attach(const Mat4& parentWorld, const Transform& local);
/// Onde a origem do objeto esta, no mundo.
Vec3 position(const Mat4& world);
```
