# 58 - O terreno e os tiros

- **Status:** done (0.38.0), visto em 2026-12-30
- **Categoria:** etapa 1 do [roteiro do terreno](../roteiro-terreno.md)
- **Aberta em:** 2026-12-30

Entra o `Terrain`, na `collision3d`: uma altura por ponto, numa grade. O `raycast`, o `sweep`, o `contact` e o `slide` já
respondem sobre ele, sozinho ou nos `Solids`, junto com as caixas. O `walk`, o `carry` e o `NavMap` são as etapas 2 e 3.

- **O raio lembra de que lado do chão está,** em vez de testar triângulo por triângulo. Na emenda entre dois, os dois
  arredondam diferente, e um raio testado em cada um escaparia pelo meio.
- **A beirada não tem parede,** e quem vem por baixo não bate. Quem fecha o lugar é o jogo, com blocos.
- **A malha que se vê tem de cortar cada casa do mesmo jeito,** do canto (0, 0) ao (1, 1).

## Como se provou

Contra uma conta lenta, com o dobro da precisão, que olha todos os triângulos de morros sorteados. Os defeitos plantados de
propósito mostraram dois buracos no teste, e o teste novo achou um defeito verdadeiro: um raio que saía do chão por baixo
batia nele. O robô da `arena` saiu idêntico nas seis fases.

## Quanto custa

Em milésimos de milissegundo, com casas de 1 m:

| | 20 x 20 m | 160 x 160 m |
|---|---|---|
| contato de um corpo | 0,42 | 0,41 |
| um passo de um tiro | 0,11 | 0,11 |
| raio de até 30 m | 0,72 | 2,0 |

O contato custa como umas vinte caixas. Se pesar no `walk`, é na etapa 2 que se vê.
