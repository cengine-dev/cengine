# Ficha de uso: pés no chão

Pôr os pés de um personagem no chão que há embaixo deles: ladeira, escada, morro. A animação continua feita no plano, e a
posição do corpo, que é das regras, não muda. Para ver funcionando: cena 23 do `diorama` (Shift com 2), e a `arena`.

## O quadro inteiro, com o casco

```cpp
#include "PesNoChao.h"                                               // pede a collision3d
using namespace cengine::collision3d;

// uma vez por modelo
const forgeanim::Limb pernas[2] = { forgeanim::findLimb(rig, "coxa_d", "canela_d", "pe_d"),
                                    forgeanim::findLimb(rig, "coxa_e", "canela_e", "pe_e") };
Feet pes;                                                            // um por corpo: ele lembra do quadro anterior

// todo quadro
forgeanim::update(ator, dt);
Transform corpo = { .position = posicao + Vec3{ 0, atraso, 0 }, .rotation = giro };   // o atraso vem do `stepLag`
corpo.position.y += forgeanim::plantFeet(ator, pernas, pes, corpo, solidos, dt, medidas, noChao && vivo).drop;
forgemesh::drawSkinned(malha, matrix(corpo), forgeanim::jointMatrices(ator), forgeanim::jointCount(ator), pele);
```

O que está preso ao corpo, como a espada ou o fogo na mão, usa o `corpo` **depois** de descer.

## O modelo

- **Precisa de joelho:** três juntas em cadeia, coxa, canela e pé. A do pé é o tornozelo.
- **Olha para +Z,** e o joelho dobra para lá.
- **A escala vem no modelo,** e não na matriz de desenho.
- **No andar, o quadril deve subir quando passa por cima do pé.** Sempre na mesma altura, o joelho parece de robô.

## Os números (`FeetSettings`), para um corpo de 1,8 m

| número | padrão | o que muda |
|---|---|---|
| `toe`, `heel`, `half` | 0,20, 0,10 e 0,09 | a sola, a partir do tornozelo. É com ela que se procura o chão |
| `up` | 0,40 | o que começa mais alto que isto é parede. Perto da altura do degrau do `walk` |
| `down` | 0,45 | o que está mais fundo é buraco, e o pé fica como na animação |
| `maxSlope` | 0,95 radiano (54 graus) | mais inclinado não serve de apoio |
| `sharpness` | 30 | quão depressa o pé acompanha um degrau. Menos é mais macio, e ele entra mais no degrau |
| `lower`, `raise` | 14 e 3 | quão depressa o corpo desce e volta. Iguais, ele quica a cada passo |
| `settle` | 12 | quão depressa a correção some em quem cai, e volta |

Num corpo maior, `scaled(medidas, 1.7f)`.

## Cuidado

- **`reset()` em quem aparece noutro lugar.** Senão o pé vem do lugar antigo.
- **Um `Feet` por corpo.** Dois corpos no mesmo dão pés que pulam.
- **Os sólidos são os de agora.** Com chão que se move, chame depois de movê-lo.
- **O tiro nasce nas regras, e a mão desceu com o corpo.** Na ladeira os dois diferem em alguns centímetros.
- **Com meio pé no degrau,** ele se apoia na quina e o resto fica no ar.
- **O pé não fica preso ao lugar.** Ele toca na altura certa, mas desliza se a animação andar noutro ritmo.

## Só a perna: `math3d/Limb.hpp`

`bend(quadril, joelho, pe, alvo, frente)` devolve os giros da coxa e da canela. Serve também a um braço. Ele só conhece aquele
membro: um alvo do outro lado do corpo atravessa a outra perna. No casco, `forgeanim::bendLimb` aplica os giros.

## Quanto custa

Cinco raios por pé. Na `arena`, de 0,02 a 0,07 ms para vinte corpos, conforme a fase. O custo cresce com o número de caixas do
lugar, porque cada raio olha todas.
