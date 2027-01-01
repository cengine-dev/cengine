# camera3d

Gerado por `tools/api.js` da cengine: não edite. Só as assinaturas; o porquê e os casos de borda estão no cabeçalho.

## modules/camera3d/include/cengine/camera3d/Camera.hpp

cengine::camera3d (task 29): a metade MECANISMO da camera 3D — as matrizes de
vista e de projecao, e a volta (um pixel vira ponto do mundo).

Extraida do `vigil` (@ `e35f67a`, `src/vigil/app/Camera.h` mais a metade de
camera do `ForgeMalha.h`), que a escreveu a mao, e do lab `diorama`, que a
EXTRAI em vez de copiar (degrau 05). Duas evidencias reais, como manda o
ADR 0002 — e o vigil esta pausado, o que pela **Emenda 1** continua valendo,
pagando o pedagio de sempre: *a suite desta engine encarna o caso de uso
dele*. Ver `tests/camera3d/CameraTest.cpp`.

```cpp
/// Os tipos moram na `math3d` desde a 0.18.0, para camera, mundo e colisao falarem o mesmo `Vec3`.
/// A camera em ORBITA: ela olha para um alvo, de uma distancia, por um angulo.
struct Orbit {
    /// Para onde a camera olha, em unidades de mundo.
    Vec3 target = {};
    /// Quanto ela esta longe do alvo.
    float distance = 10.0f;
    /// **O GIRO em torno do eixo vertical (+Y), em RADIANOS.** Sem ele, um quadrado do chao projeta num RETANGULO alinhado aos eixos — e retangulo alinhado e indistinguivel de desenho 2D chapado.
    float yaw = 0.0f;
    /// **A ELEVACAO acima do plano do chao, em RADIANOS.** pi/2 de cima, a prumo — o chao nao encolhe pi/6 (30 graus) a proporcao 2:1 do Diablo 2.
    float pitch = 0.0f;
};
/// Onde a camera esta, no mundo.
Vec3 eye(const Orbit& orbit);
/// A matriz de VISTA: mundo -> espaco da camera (olhando para -Z).
Mat4 view(const Orbit& orbit);
/// A camera NOS OLHOS: fica num ponto e olha para um lado.
struct Look {
    Vec3 position = {};
    float yaw = 0.0f; // em volta de +Y, em radianos.
    float pitch = 0.0f; // em radianos.
};
/// Ate onde se olha para cima e para baixo.
inline constexpr float kSteepestLook = 1.553343f;
/// Para onde os olhos apontam, com comprimento 1.
Vec3 forward(const Look& look);
/// Vira a cabeca.
Look turned(Look look, float right, float up, float steepest = kSteepestLook);
/// Um passo pedido no corpo, em x para a direita e em z para TRAS, vira a direcao no mundo.
Vec3 heading(const Look& look, const Vec3& step);
Mat4 view(const Look& look);
/// **Entrada degenerada devolve a matriz ZERADA**, e nao uma projecao plausivel.
bool degenerada(const Mat4& m);
/// Projecao ORTOGRAFICA.
Mat4 orthographic(float halfWidth, float aspect, float nearPlane, float farPlane);
/// Projecao em PERSPECTIVA.
Mat4 perspective(float fovY, float aspect, float nearPlane, float farPlane);
/// **A MIRA: um pixel vira ponto do mundo**, no plano horizontal `planeY`.
bool unproject(const Mat4& viewProj, float screenX, float screenY, float viewportW, float viewportH, float planeY, Vec3& outWorld);
```
