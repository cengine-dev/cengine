# 59 - Andar no terreno

- **Status:** done (0.39.0), visto em 2026-12-30
- **Categoria:** etapa 2 do [roteiro do terreno](../roteiro-terreno.md)
- **Aberta em:** 2026-12-30

O `walk` e o `carry` passam a saber do `Terrain`. Para o `walk`, ele é mais uma rampa: as regras de andar, cair, escorregar
e subir degrau não mudaram, e quem não tem terreno responde igual a antes, bit a bit.

- **Tropeçar na emenda,** o risco principal do roteiro, apareceu, e tem uma regra só: tocar numa aresta ou num ponto só
  conta se nada do que chega ali passa do plano do toque. Senão quem responde é a face vizinha. Vale para o que apoia e
  para o que barra.
- **O que passa de 45 graus barra sempre,** por mais baixo que seja. Degrau é só de bloco.
- **Na borda da grade** o bloco vizinho tem de estar rente.

## Como se provou

Plano, dá o mesmo que um bloco. Inclinado, de 5 a 60 graus e em três tamanhos de casa, o mesmo que a rampa de hoje. Em 40
morros sorteados, os pés nunca saem do chão nem entram nele, e a velocidade vista de cima é a pedida. Em outros 60, com
paredões, blocos e tábuas, ninguém entra em nada nem trava no ar. Sete defeitos plantados de propósito, todos pegos.

## Quanto custa

| | um passo do `walk`, em milésimos de ms |
|---|---|
| morro de 40 x 40 m, feito de blocos | 112 |
| o mesmo, de `Terrain`, com casas de 1 m | 2,1 |
| com casas de 0,5 m | 3,5 |
| com casas de 0,25 m | 7,5 |
| uma rampa, para comparar | 1,5 |

De 20 a 160 m, o custo é o mesmo.

## Fica para as próximas

**Uma face que passa de 45 graus por pouco barra sem dar para ver.** Aconteceu na cena 20. O script que faz o morro
(etapa 4) tem de avisar onde elas estão, ou pintá-las.
