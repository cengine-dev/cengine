# 49 - Revisão do ciclo da navegação

- **Status:** done (0.30.0), aprovada em 2026-12-29
- **Categoria:** etapa 5 do [roteiro da navegação](../roteiro-navegacao.md)
- **Aberta em:** 2026-12-29

## O que entrou (0.30.0)

- **`Follower`:** ir atrás de quem anda. Era a mesma conta escrita duas vezes, na `arena` e na cena 17. As partidas do
  robô ficaram idênticas, bit a bit, em mil por fase.
- **A `navigation3d` deixou de ser experimental.** A `arena` usa as três peças.
- **A primeira ficha de uso da `cengine`:** [navegação](../../docs/navegacao.md).

## O que o ciclo prometia

| | |
|---|---|
| o mapa sai só das caixas | sim |
| ninguém preso, em mil partidas do robô por fase | sim. Eram 41 em 4 mil no começo do ciclo |
| corpos de tamanhos diferentes, caminhos diferentes | sim |
| o código de caminho da arena encolhe | de 228 para 42 linhas |
| 60 quadros por segundo | sim: média de 16,7 ms nas quatro fases, e nada acima de 25 ms nas trocas |
| vitórias do robô a até 3 pontos | **não** na cripta (+18) e na muralha (-9). Explicado, e o dono jogou e manteve |

O resto está na [revisão do ADR 0004](../decisions/0004-evoluir-por-jogo-alvo.md) e na
[oitava revisão de saúde](../revisao-de-saude.md).
