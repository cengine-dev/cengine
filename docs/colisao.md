# Ficha de uso: colisão

Andar sem atravessar parede, subir escada e rampa, cair, ser levado por um elevador, e saber o que um tiro acerta
(`cengine::collision3d`). Para ver funcionando, no `diorama`: a cena da altura (`=`), a dos blocos tortos (`.`), a dos
caminhos (`;`), a do chão que se move (`,`) e a do terreno (`/`). Num jogo: tudo o que anda e voa na `arena`.

São perguntas soltas: cada uma recebe as formas e responde. Nada fica guardado, e **nada se mexe sozinho**. Quem muda a
posição é o jogo.

**Como ligar:** `CENGINE_BUILD_COLLISION3D` no CMake, ou `<CengineCollision3D>true</CengineCollision3D>` no MSBuild. A
`math3d` vem junto.

## Qual pergunta usar

| você quer | use |
|---|---|
| um personagem com chão, escada, rampa e queda | `walk` |
| algo que flutua, ou um jogo num plano só | `slide` |
| elevador, plataforma, porta de correr | `carryOrStop`, ou `carry` |
| um tiro com espessura: flecha, bola de fogo | `sweep` |
| ver o que está na mira, ou achar o chão embaixo | `raycast` |
| saber se dois corpos se tocam, e como separá-los | `contact` |
| ir de um lugar ao outro sozinho | a [navegação](navegacao.md), que usa esta |

## As formas

```cpp
using namespace cengine::collision3d;

std::vector<Aabb> retas = { { { -10, -1, -10 }, { 10, 0, 10 } } };   // o chão: dois cantos
std::vector<Obb>  giradas;                                           // rampas e muros tortos
giradas.push_back({ .center = { 0, 0.5f, 0 }, .half = { 2, 0.2f, 3 },
                    .rotation = fromAxisAngle({ 1, 0, 0 }, 0.35f) });
const Solids lugar{ retas, giradas };

const Capsule corpo = standing(pes, 1.8f, 0.4f);                     // altura e raio
```

- **`Aabb`:** caixa reta. Chão, parede, degrau. É a mais barata: use sempre que der.
- **`Obb`:** caixa em qualquer posição. `half` é **metade** do tamanho.
- **`Terrain`:** um morro, um vale. Uma altura por ponto, numa grade. Veja [o terreno](#7-o-terreno).
- **`Solids`:** as duas listas e o terreno juntos. Ele só aponta para eles, então **tudo precisa continuar vivo**. Quem só tem
  caixas retas passa a lista direto.
- **`Capsule`:** o corpo. `a` e `b` são os centros das pontas redondas. Com os dois iguais, é uma esfera.

## 1. Andar com chão: `walk`

```cpp
queda -= kGravidade * dt;                                   // a gravidade é do jogo
const Walk passo = walk(corpo, { vx, queda, vz }, dt, lugar, 0.35f);
pes = pes + passo.displacement;
queda = passo.verticalVelocity;                             // zero se pousou ou bateu a cabeça
```

| número | padrão | o que muda |
|---|---|---|
| `stepHeight` | 0 | o degrau que se sobe andando. Com zero, qualquer caixa é parede |
| `maxSlope` | 45 graus, em radianos | a rampa mais inclinada em que se anda. Acima disso é parede, e quem cai nela escorrega |

| o que volta | o que quer dizer |
|---|---|
| `displacement` | o que coube. Some à posição |
| `verticalVelocity` | a velocidade para o próximo passo |
| `grounded` | há chão sob os pés |
| `stepped` | quanto da altura mudou por degrau. É do `stepLag` |

**A escada não tremer na tela:** a altura muda depressa a cada degrau. Quem suaviza é o desenho:

```cpp
atraso = stepLag(atraso, passo.stepped, dt);                // `sharpness` maior acompanha antes. O padrão é 11
desenharEm(pes + Vec3{ 0, atraso, 0 });
```

**Cuidado**

- **Na rampa, visto de cima, a velocidade é a do plano.** Subir mais devagar é escolha do jogo: mude o que você pede.
- **Os pés ficam um pouco acima da rampa,** porque quem se apoia é a ponta redonda. Com raio de 0,4 m: 3 cm a 20 graus, 6 a
  30.
- **Quem desenha o atraso usa `stepped`, e não a mudança de altura.** Com a altura toda, quem sobe a rampa aparece dentro
  dela.
- **Piso de degrau** mais curto que meio raio pode barrar.

## 2. Andar sem chão: `slide`

```cpp
pes = pes + slide(corpo, velocidade * dt, lugar);
```

Devolve o que coube: contra a parede, sobra o que corre ao longo dela. Com deslocamento zero, tira de dentro de uma
caixa quem começou nela.

**Cuidado.** Contra uma caixa mais baixa que o raio, a ponta redonda **sobe** nela. Num jogo de um plano só, faça as
caixas mais altas que o raio.

## 3. Tiros: `sweep`

Olha o caminho inteiro do passo, e não só o fim. Por isso o tiro rápido não atravessa parede fina.

```cpp
const Ray passo = { bola, velocidade, length(velocidade) * dt };
if (const auto toque = sweep(passo, kRaio, lugar))
    bola = bola + normalized(velocidade) * toque->distance; // parou encostada
```

`distance` é quanto o **centro** da esfera andou, `point` é onde ela toca, e `normal` aponta do alvo para ela.

**Cuidado.** Contra um alvo que também anda, tire o movimento dele: o caminho é `velocidade - velocidadeDoAlvo`, com o
alvo onde estava no começo do passo.

## 4. Raio: `raycast`

```cpp
if (const auto piso = raycast({ pes + Vec3{ 0, 1, 0 }, { 0, -1, 0 }, 2.0f }, lugar))
    marcarNoChao(piso->point, piso->normal);
```

A direção não precisa ter tamanho 1. Quem nasce dentro de uma forma acerta na hora, com distância zero.

## 5. Encostar: `contact`

```cpp
if (const auto toque = contact(corpo, outro))
    pes = pes + toque->normal * toque->depth;               // quem cede é escolha do jogo
```

A `normal` aponta para fora da **segunda** forma: é para onde a primeira tem de ir.

**Encostar conta, em todas as perguntas.** O contato sai com `depth` zero.

## 6. O chão que se move: `carryOrStop` e `carry`

Elevador, plataforma, ponte que recolhe, porta de correr, prensa. Os blocos são do jogo: ele diz quanto cada um quer
andar, e a engine diz para onde vão os corpos. **A ordem importa:**

```cpp
Mover anda[] = { { .box = 7, .by = velocidade * dt } };             // qual da lista, e quanto NESTE passo

const auto levados = carryOrStop(corpos, lugar, anda);              // 1. leva e empurra os corpos
for (size_t i = 0; i < levados.size(); ++i)
    pes[i] = pes[i] + levados[i].displacement;
retas[7] = { retas[7].min + anda[0].by, retas[7].max + anda[0].by }; // 2. os blocos andam, com o `by` que voltou
walk(...);                                                          // 3. os corpos andam, como sempre
```

Fora dessa ordem, quem está em cima fica um passo atrás do chão, e treme.

- **`carryOrStop`:** o bloco para diante de quem não tem para onde ir. O `by` dele volta zerado.
- **`carry`:** um corpo só, e quem decide é você: `squeezedBy` diz qual bloco o espreme. Para ferir, ou matar.

| o que volta, por corpo | o que quer dizer |
|---|---|
| `displacement` | quanto ele foi levado e empurrado. Some à posição |
| `on` | qual dos `movers` é o chão dele |
| `squeezedBy` | qual o espreme. No `carryOrStop`, nunca vem |

**Quanto custa:** quem é levado paga cerca de meio `walk`. Quem está longe, 0,05
milésimo de milissegundo por bloco que anda.

**Cuidado**

- **Some posições, e não passos.** Guarde onde o bloco está entre as duas pontas, e calcule a caixa dali. Somando `by` por
  uma hora, ele sai do lugar.
- **Quem está em cima vai junto, também quando a ponte recolhe.** Para derrubá-lo, algo tem de segurar o corpo: a ponte da
  `arena` entra por baixo de uma parede.
- **Um elevador que é um pilar** subindo do chão não tem embaixo, e não espreme ninguém ao descer.
- **Quem pula não leva a velocidade do chão.** Se o jogo quiser, ela é `displacement / dt`.
- **O bloco só anda, e não gira.** Porta de dobradiça e ponte levadiça ainda não.
- **Os inimigos:** o mapa deles precisa saber que o bloco saiu. Veja o `refresh`, na [navegação](navegacao.md).

## 7. O terreno

Todas as perguntas acima o aceitam, dentro do `Solids`. Blocos, escadas e elevadores funcionam em cima dele.

```cpp
std::vector<float> alturas(41 * 41);                                // linha a linha: 41 pontos em X, por 41 em Z
const Terrain morro{ .heights = alturas, .columns = 41, .rows = 41, .cell = 1.0f, .origin = { -20, 0, -20 } };
const Solids  lugar{ retas, giradas, morro };

if (const auto y = heightAt(morro, x, z))                           // para pousar uma árvore, ou alguém que nasce
    plantarEm({ x, *y, z });
```

**Num arquivo de cena,** é a linha `terrain`, e `cena.terrain.shape()` dá o `Terrain` pronto. No Blender, uma malha na
coleção `terreno` vira essa linha: a função `terreno`, no `tools/desenho_de_cena.py` do `diorama`, faz uma a partir das
alturas.

**Que casa usar** (`cell`). 1 m serve para morros. Com 0,5 m o `walk` custa quase o dobro, e com 0,25 m, quatro vezes.
**O tamanho do terreno não pesa no andar:** 20 ou 160 m custam o mesmo.

**Cuidado**

- **A malha que se vê tem de cortar cada casa igual:** do canto de menor X e Z ao oposto. Senão pisa-se um pouco acima ou
  um pouco dentro do que se vê. A função `terreno` já corta assim.
- **A beirada não tem parede,** e fora da grade não há chão. Feche-a com blocos.
- **O que passa de `maxSlope` barra, mesmo por pouco,** e não dá para ver. Pinte de outra cor: a função `terreno` já
  separa as duas partes.
- **`stepHeight` é só de blocos.** Uma face íngreme do terreno barra, por mais baixa que seja.
- **Não tem caverna nem beiral:** é uma altura só por ponto. Se um lugar pedir, faça com blocos por cima.
- **Ele não muda durante o jogo** sem refazer o mapa dos inimigos.

## Quanto custa

Um corpo, no computador em que a `arena` é feita, em milésimos de milissegundo:

| caixas no lugar | `walk` | `slide` | `raycast` | `sweep` |
|---|---|---|---|---|
| 10 | 0,7 | 0,3 | 0,1 | 0,2 |
| 30 | 2,2 | 0,9 | 0,3 | 0,5 |
| 100 | 8,8 | 3,6 | 1,0 | 1,6 |

- **Cada pergunta olha todas as caixas,** a menos que você dê um índice. Vinte corpos entre 100 caixas levam uns 0,2 ms por
  quadro.

### Com muitos blocos: o `Index`

```cpp
#include <cengine/collision3d/Index.hpp>

const Index  indice{ Solids{ retas, giradas, terreno } };      // ao carregar, uma vez
const Solids lugar{ retas, giradas, terreno, &indice };        // daí em diante, use este
```

A resposta é a mesma, bit a bit. Muda o preço (20% dos blocos girados, um a cada 9 m²):

| blocos | `walk` sem | `walk` com | raio de 30 m sem | raio de 30 m com | montar |
|---|---|---|---|---|---|
| 10 | 0,8 | 0,4 | 0,2 | 0,1 | 0,7 |
| 100 | 6,2 | 0,6 | 1,5 | 0,3 | 4 |
| 1.000 | 45 | 0,6 | 16 | 0,5 | 80 |
| 10.000 | 481 | 0,9 | 150 | 0,7 | 1.900 |

- **Um bloco mudou de lugar?** `indice.update(lugar, qual)`, e `true` no fim se ele é dos girados. Sem isso ele some de onde
  foi, sem aviso. Entrou ou saiu um? Monte outro.
- **Abaixo de uns 50 blocos** tanto faz. A `arena` não usa.
- **Ele só aponta para os blocos** pela ordem em que estão. Um índice com a conta errada de blocos é ignorado.
- **O terreno,** com casas de 1 m: 1,5 a 2 no `walk`, 0,1 num passo de tiro, e de 0,7 a 2 num raio de 30 m.
- **Blocos girados:** com um terço deles, o `walk` custou o mesmo, e as outras perguntas, até 70% mais.

## O que ela não faz

- **Não empurra nada.** Massa, tombo e pilha de caixas são dos [corpos soltos](fisica.md).
- **O `walk` não sabe que um bloco andou.** Quem leva e empurra é o `carry`, antes dele.
- **Não bate em malha qualquer.** Só em caixas, terreno e corpos redondos.
- **O corpo do `walk` fica sempre em pé.** Deitado ou girado, só no `contact` e no `slide`.
