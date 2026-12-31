# Ficha de uso: primeira pessoa

Ver pelos olhos de alguém: olhar com o mouse, andar com WASD e atirar para onde se olha. São peças da `camera3d` e do
`input`. Para ver funcionando: cena 21 do `diorama`, tecla `\`. Num jogo: a `arena`, com a tecla `C`.

## O quadro inteiro

```cpp
#include <cengine/camera3d/Camera.hpp>
#include <cengine/input/Keyboard.hpp>
#include <cengine/input/Mouse.hpp>
using namespace cengine::camera3d;

Look olhos;                                                          // guarde de um quadro para o outro

mouse.capture(lutando);                                              // todo quadro: preso ou não
const auto andou = mouse.readMotion();                               // uma vez por quadro
olhos = turned(olhos, andou.right * passo, -andou.down * passo);     // o mouse conta para BAIXO

const auto pedido = heading(olhos, { teclado.heldAxis('a', 'd'), 0.0f, teclado.heldAxis('w', 's') });
corpo = walk(...);                                                   // com a direção do `pedido`
olhos.position = corpo + Vec3{ 0.0f, 1.65f + atraso, 0.0f };         // o atraso vem do `stepLag`

const Mat4 camera = multiply(perspective(1.05f, aspecto, 0.05f, 120.0f), view(olhos));
const Vec3 tiro = forward(olhos);
```

## Os números

| número | bom começo | o que muda |
|---|---|---|
| `passo` | 0,002 radiano por passo do mouse | a rapidez da mão. Deixe quem joga escolher: a `arena` vai de 0,0004 a 0,004 |
| altura dos olhos | 1,65 m, num corpo de 1,8 | |
| abertura | 1,05 radiano (60 graus de cima a baixo) | 91 graus de lado a lado em 16:9. Mais aberta deforma as bordas |
| plano de perto | 0,05 m | menor que o raio do corpo, ou a parede encostada some |
| `steepest` | 89 graus | até onde se olha para cima e para baixo |

## Cuidado

- **Não multiplique o mouse pelo tempo do quadro.** O `readMotion` já é distância, e não velocidade.
- **`readMotion` consome.** Quem lê duas vezes no quadro recebe zero na segunda.
- **Pedir não é ter.** O `isCaptured()` pode dizer `false` com o pedido feito: a janela perdeu o foco, ou ESC soltou o mouse.
  Avise na tela que um clique o prende de novo.
- **Solte o mouse fora da luta,** nos menus e ao sair da cena.
- **Suba a escada com o `stepLag`** (ficha da [colisão](colisao.md)). Sem ele a vista salta a cada degrau, e enjoa.
- **O tiro sai da mão, e a mira é dos olhos.** Paralelo ao olhar, ele nunca chega à mira. Ache o ponto que os olhos veem,
  com `sweep`, e atire da mão até ele. O `Partida::atirarPelosOlhos` da `arena` faz assim.
- **O som gira com a cabeça:** `Listener::right` é `heading(olhos, { 1, 0, 0 })`.
- **O `yaw` zero olha para -Z,** e crescer vira para a esquerda.

## O que está à vista: `math3d/Bounds.hpp`

```cpp
const Frustum vista = frustumOf(camera);
if (touches(vista, { centro, raio })) { ... }                        // pode errar para mais, nunca para menos
```

No desenho não é preciso: o casco já deixa de fora o que não se vê. Serve às regras: só animar, ou só pensar, quem está na
tela. Para saber quem faz sombra, use `openTowardViewer`, que não corta o que está entre a luz e o lugar.

## Quanto custa

As contas da câmera não se medem. Cada `touches` são seis planos. O que pesa é o desenho: de dentro se vê ao longe, e a
sombra pede duas áreas (ficha da [sombra](../../platform-theforge-common/docs/sombra.md)). Na placa integrada do dono, a
`arena` foi de 4,2 ms de cima para 5,5 pelos olhos, na fase mais pesada.
