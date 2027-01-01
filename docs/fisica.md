# Ficha de uso: corpos soltos

A caixa que cai, tomba e empilha, o barril que rola, o que voa com a explosão (`cengine::physics3d`, **EXPERIMENTAL**: nenhum
jogo a usou ainda). Para ver funcionando: a cena 25 do `diorama`, em SHIFT e 4.

**Como ligar:** `CENGINE_BUILD_PHYSICS3D` no CMake, ou `<CenginePhysics3D>true</CenginePhysics3D>` no MSBuild. A `collision3d`
vem junto.

## O que é corpo solto, e o que não é

| | use |
|---|---|
| caixote, barril, bola, destroço, dominó | `World` |
| personagem, inimigo | `walk`, da [colisão](colisao.md). Ele empurra os corpos com o `push` |
| flecha, bala | `sweep`. Se ela tem de quicar e rolar, aí sim um corpo |
| chão, parede, rampa, morro | o `Solids` de sempre |
| elevador, porta | um `Mover`, que o `carry` e o `step` recebem |

## O começo

```cpp
using namespace cengine::physics3d;

World fisica;                                                  // um por lugar
const BodyId caixa = fisica.add({ .shape = Shape::box({ 0.4f, 0.4f, 0.4f }),   // METADE do tamanho
                                  .position = { 0, 3, 0 },                     // do centro
                                  .mass = 20 });
fisica.step(dt, lugar);                                        // uma vez por passo, sempre com o mesmo dt
const Body& b = fisica.body(caixa);
desenhar(cubo, matrix({ .position = b.position, .rotation = b.rotation, .scale = b.shape.half * 2.0f }));
```

`Shape::ball(raio)` e `Shape::capsule(altura, raio)`, em pé ao longo do Y dela. O `BodyId` de quem saiu não volta a valer:
`has` diz se ele ainda está lá.

## Com alguém andando entre eles

A ordem importa:

```cpp
fisica.push(corpo, querIr, 500.0f);                            // 1. a velocidade que ele QUER, e a força em newtons
fisica.step(dt, lugar, blocosQueAndam);                        // 2. os corpos
moverOsBlocos();                                               // 3. os elevadores
obstaculos = rampas;                                           // 4. as caixas soltas barram quem anda
fisica.collectBoxes(obstaculos);
const Walk passo = walk(corpo, querIr, dt, Solids{ caixas, obstaculos }, 0.35f);
```

- **A força:** 400 empurra uma caixa de 60 kg, e uma de 200 não sai do lugar.
- **Nos passos 1 e 2 o `lugar` é só o que é fixo.** As caixas soltas entram só no do `walk`.
- **Se o `lugar` tem um `Index`, a lista do passo 4 não o aproveita:** ela muda a cada passo. Com poucas caixas não pesa.

## Os números

| `BodyDesc` | padrão | o que muda |
|---|---|---|
| `mass` | 10 kg | quanto pesa contra os outros, e contra quem empurra. Não muda a queda |
| `friction` | 0,6 | 0 é gelo, 1 é borracha. Vale a média (geométrica) dos dois que se tocam: num chão comum, abaixo de 0,22 escorrega em 20 graus |
| `bounce` | 0 | 1 volta com a mesma velocidade. Uma bola de borracha: 0,6 |
| `rolling` | 0,02 | quanto o chão segura o que rola. Com zero, a bola não para |
| `damping`, `spinDamping` | 0,05 e 0,3 | quanto o ar freia, por segundo |

| `WorldSettings` | padrão | o que muda |
|---|---|---|
| `gravity` | 9,81 para baixo | um jogo de ação costuma pedir de 15 a 20, a mesma de quem anda |
| `hitSpeed` | 1 m/s | batida mais fraca não vira um `Hit` |
| `substeps` | 4 | mais deixa a pilha alta mais firme, e custa quase na proporção |

## Pancada, explosão e som

```cpp
fisica.impulse(caixa, onde, direcao * 200.0f);                 // massa vezes a velocidade que se quer dar
fisica.blast(centro, 5.0f, 180.0f);                            // raio e força no centro
for (const Hit& h: fisica.hits())                              // as batidas novas do último passo
    tocar(Som::Madeira, h.point, std::min(1.0f, h.speed / 8.0f));
```

Para o tiro que acerta uma caixa: `fisica.raycast(raio)` diz qual, e o `impulse` a joga.

## Quanto custa

| | por passo |
|---|---|
| 100 corpos caindo, todos se tocando | 0,10 ms |
| 300 | 0,31 ms |
| 1000 | 2,8 ms |
| parados, quantos forem | quase nada: dormem |

O corpo que para dorme com o monte em que está, e acorda quando algo encosta, quando um `Mover` anda embaixo dele, ou com um
`impulse`. **Se um bloco do lugar some sem ser `Mover`, chame `wake`** com a área dele, ou a caixa de cima fica no ar.

## O que ela não faz

- **Não tem dobradiça nem corda:** sem porta que gira, corrente ou corpo mole.
- **O personagem não é um corpo:** uma caixa que cai nele não o derruba. Leia o `hits` ou meça a distância, e decida no jogo.
- **Bola e cápsula não barram quem anda.** Só as caixas saem no `collectBoxes`. Ele as empurra do mesmo jeito.
- **A explosão passa por parede.** Para não passar, teste antes com um `raycast`.
- **O bloco que para de uma vez joga para cima o que leva.** É o certo, mas incomoda: suavize a parada do elevador.
- **A aresta de uma caixa pode entrar na crista fina de um terreno.** Quem bate no morro são os cantos e as faces.
- **Um monte grande demora a dormir:** com 300 corpos caídos de qualquer jeito, até 20 segundos.
