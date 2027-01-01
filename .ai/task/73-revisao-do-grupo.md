# 73 - Revisão do ciclo dos inimigos em grupo

- **Status:** in-progress, à espera do dono
- **Categoria:** etapa 5 do [roteiro dos inimigos em grupo](../roteiro-grupo.md)
- **Aberta em:** 2027-01-01
- **Entrega:** 0.49.1

## O que entrou

- **Deixam de ser experimentais** o `separate`, o `surround` e o `takeTurns`. Nada mais é, na `cengine`.
- **A conta de afastar corpos existe uma vez só.** A da `arena` saiu (task 28 de lá), e a troca achou um defeito na nossa.
- **A [ficha](../../docs/grupo.md)** ganhou o que só se aprendeu no jogo: o alvo que corre mais que eles, e a beirada ocupada.

## Saúde do código

- **As cópias:** `cengine` 2,4%, casco 8,3%, `diorama` 31,1%, `arena` 4,1%. Ninguém cresceu além de 0,4 ponto: na `arena` são a
  música e as cores da fase nova, que são dados.
- **O arco em volta do jogador** estava em dois lugares da `arena`, no robô e no teste. Virou `tools/Arco.h`. O `diorama` tem o seu.

## O que o ciclo prometia

| | |
|---|---|
| com o jogador andando, oito ocupam mais de 180 graus | **não**, na `arena`: 100 com ele correndo sem parar, porque corre o dobro deles. Parado, 298. No `diorama`, com o alvo mais lento, 273 |
| nunca mais de dois armam o golpe juntos | sim |
| dois se cruzam num corredor sem travar, e ninguém cai da beirada | sim |
| vinte corpos abaixo de 0,5 ms | sim: 0,03 |
| as sete fases idênticas no robô enquanto nada se liga | sim, até a etapa 4. Na 5 elas mudam de propósito, com a mesma dificuldade |
