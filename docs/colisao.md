# Ficha de uso: colisão

Andar sem atravessar parede, subir escada e rampa, cair, e saber o que um tiro acerta (`cengine::collision3d`). Para ver
funcionando, no `diorama`: a cena da altura (`=`), a dos blocos tortos (`.`) e a dos caminhos (`;`). Num jogo: tudo o
que anda e voa na `arena`.

São perguntas soltas: cada uma recebe as formas e responde. Nada fica guardado, e **nada se mexe sozinho**. Quem muda a
posição é o jogo.

**Como ligar:** `CENGINE_BUILD_COLLISION3D` no CMake, ou `<CengineCollision3D>true</CengineCollision3D>` no MSBuild. A
`math3d` vem junto.

## Qual pergunta usar

| você quer | use |
|---|---|
| um personagem com chão, escada, rampa e queda | `walk` |
| algo que flutua, ou um jogo num plano só | `slide` |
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
- **`Solids`:** as duas listas juntas. Ele só aponta para elas, então **as listas precisam continuar vivas**. Quem só tem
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

## Quanto custa

Um corpo, no computador em que a `arena` é feita, em milésimos de milissegundo:

| caixas no lugar | `walk` | `slide` | `raycast` | `sweep` |
|---|---|---|---|---|
| 10 | 0,7 | 0,3 | 0,1 | 0,2 |
| 30 | 2,2 | 0,9 | 0,3 | 0,5 |
| 100 | 8,8 | 3,6 | 1,0 | 1,6 |

- **Cada pergunta olha todas as caixas.** Vinte corpos entre 100 caixas levam uns 0,2 ms por quadro. Com muitas centenas,
  passe só as que estão perto.
- **Blocos girados:** com um terço deles, o `walk` custou o mesmo, e as outras perguntas, até 70% mais.

## O que ela não faz

- **Não empurra nada.** Sem massa, sem impulso, sem pilha de caixas que cai.
- **Não carrega ninguém.** Quem está em cima de uma plataforma que anda não vai junto: some o movimento dela ao corpo.
- **Não tem terreno nem malha.** Só caixas e corpos redondos.
- **O corpo do `walk` fica sempre em pé.** Deitado ou girado, só no `contact` e no `slide`.
