# Ficha de uso: navegação

Por onde um corpo pode andar, e como ir de um lugar ao outro (`cengine::navigation3d`). Para ver funcionando: cena 17
do `diorama`, tecla `;`. Num jogo: os inimigos da `arena`.

São três peças. O `NavMap` se usa sozinho, e o `Follower` anda por ele.

**Como ligar:** `CENGINE_BUILD_NAVIGATION3D` no CMake, ou `<CengineNavigation3D>true</CengineNavigation3D>` no MSBuild.
A `collision3d` vem junto.

## 1. O mapa: `NavMap`

**Para que serve.** Saber onde um corpo fica em pé e para onde sai dali. Você dá as caixas da colisão e as medidas do
corpo. Escada, rampa, beirada, ponte e passagem estreita aparecem sozinhas: ninguém declara nada.

```cpp
#include <cengine/navigation3d/Follower.hpp>   // traz o NavMap junto

const Walker corpo = { .radius = 0.4f, .height = 1.8f, .stepHeight = 0.35f };
const NavMap mapa{ caixas, corpo };            // ao carregar o lugar, uma vez
```

| número | padrão | o que muda |
|---|---|---|
| `radius`, `height` | 0,4 e 1,8 | o corpo. **Cada tamanho pede um mapa:** o grande não passa onde o pequeno passa |
| `stepHeight` | 0,35 | o degrau que ele sobe andando. Use o mesmo no `walk` |
| `maxSlope` | 45 graus, em radianos | a rampa mais inclinada que ele sobe. Use o mesmo no `walk` |
| `cellSize` | 0,2 | de quanto em quanto se olha o chão. Dobrar deixa cerca de quatro vezes mais leve |

**Que célula usar.** Meio raio é um bom começo, e o raio inteiro ainda acha passagens retas com 1 cm de sobra. Acima
do raio, uma passagem justa pode sumir.

**Quanto custa.** Montar leva de 12 a 39 ms numa fase da `arena`, e 175 ms em 40 x 40 m com 200 caixas. **Monte ao
carregar, e nunca no meio do jogo.** Se várias partidas usam o mesmo lugar, divida o mesmo mapa.

**Num morro:** passe `Solids{ caixas, giradas, terreno }`. Em 40 x 40 m, com casas de 1 m, leva 112 ms aberto, 165 ms com
um paredão no meio e 345 ms com 40 pedras. O vale da `arena`, com muros, pedras e tochas, leva 540. Com casas de meio
metro, quase o dobro. Uma passagem mais estreita que o corpo,
entre uma parede e uma face íngreme, pode ficar fora do mapa mesmo que ele se esprema por ela.

**Com rampas e muros tortos:** passe `Solids{ caixas, giradas }`. Cada bloco girado soma de 5 a 50 ms, conforme o
tamanho. A ladeira da `arena`, com seis blocos e dois tamanhos de corpo, leva uns 250 ms.

### Quando uma porta abre ou uma ponte some: `refresh`

```cpp
mapa.refresh(semAPonte, ponte);                // quando ela começa a sair. `ponte`: a caixa que ela ocupava
mapa.refresh(comAPonte, ponte);                // quando ela volta ao lugar
```

Refaz só o pedaço em volta, e o mapa fica **igual ao montado do zero**. O primeiro argumento é o mundo **inteiro** de
agora, sem os blocos que estão no meio do caminho: por ali não se passa.

**Quanto custa,** num pedaço de 4 x 2 m, por tamanho de corpo: 1 ms no plano, até 5 perto de escada, e até 27 perto de
rampa íngreme. Um quadro tem 16,7. **Refaça quando o bloco sai e quando chega, e nunca a cada passo.**

**Cuidado**

- **O mapa não cresce.** Monte-o com o mundo do tamanho que ele vai ter.
- **Se várias partidas dividem o mapa,** refaça uma cópia. Copiar leva bem menos que refazer.
- **Um caminho pedido antes** pode passar por onde já não dá. O `Follower` pergunta de novo sozinho, em 0,2 s.

## 2. O caminho: `NavMap::path`

**Para que serve.** Os pontos por onde ir. Reto quando dá, e dobrando rente às quinas.

```cpp
const Path caminho = mapa.path(inimigo, jogador);
// caminho.points: por onde ir, em linha reta de um ao outro
// caminho.reaches: chega mesmo? Se não, o último ponto é o lugar mais perto
```

| o que volta | o que quer dizer |
|---|---|
| pontos, e `reaches` verdadeiro | siga, e chega |
| pontos, e `reaches` falso | siga, e pare no mais perto que dá |
| nenhum ponto | quem parte está no ar ou fora do mapa: espere ele pisar |

**Quanto custa.** De 0,01 a 0,07 ms em média nas fases da `arena`. Em 40 x 40 m, de 0,1 a 0,3 em média, e mais de 1 ms
na pior.

**Cuidado.** Ande com o `collision3d::walk`, as mesmas medidas e gravidade. O mapa promete o que o `walk` faz.

## 3. Perseguir: `Follower`

**Para que serve.** Ir atrás de quem anda. Ele pergunta cinco vezes por segundo e segue os pontos no meio.

```cpp
Follower seguidor;                             // um por corpo

seguidor.tick(dt);                             // todo passo, ande ele ou não
if (const auto mira = seguidor.aim(mapa, pes, jogador))
    ...                                        // um passo na direção de `mira`, com o `walk`
else
    ...                                        // chegou, ou está o mais perto que dá
```

| número | padrão | o que muda |
|---|---|---|
| `interval` | 0,2 s | o tempo entre perguntas. Menor reage antes, e custa mais |
| `arrive` | 0,05 m | a que distância um ponto conta como alcançado. Tem de ser maior que um passo |
| `wait` | 0 | quanto falta para a primeira pergunta. Com muitos corpos, dê um valor a cada um |

**Quanto custa.** 20 corpos em 40 x 40 m: de 0,2 a 0,5 ms por quadro. Perguntando a cada quadro, seriam de 3 a 6.

**Cuidado.** Decidir quem ataca, quando parar e quando recuar é do jogo.

## Quando não usar

- **Sem obstáculos, ou com um ou dois.** Andar reto com o `walk`, que desliza nas paredes, resolve.
- **Para encurralar o jogador.** Todos vão pelo mesmo caminho, em fila. Cerco combinado é outra ferramenta.

## O que ele não faz

- **Não pula nem cai.** O mapa só usa o que se anda na ida e na volta. Quem for parar em cima de um muro, de onde só se
  sai caindo, fica lá com `reaches` falso.
- **Não desvia de outro corpo.** Afastar os corpos é do jogo. **Um empurrão reto trava quem se cruza**, e pode jogar
  alguém da beirada: veja o `separar` do `MundoDeCaminhos`, no `diorama`.
