# 40 - Revisão do ciclo da altura

- **Status:** done (0.25.0), vista na arena e no `diorama` em 2026-12-28
- **Categoria:** etapa 6 do [roteiro da altura](../roteiro-altura.md)
- **Aberta em:** 2026-12-28

## O que entrou

- **`collision3d::stepLag`:** quanto o desenho fica atrás da altura na escada.
- **`walk` deixou de ser experimental.** Nada mudou nele desde a 0.24.0.
- **`tools/copias.js`** também compara cada arquivo com ele mesmo.

## Por que `stepLag` é da engine

É uma conta de uma linha, e a parte difícil não é a conta: é que ela só vale para quem
**anda**. O `diorama` sabia disso e a arena não. A documentação diz a regra uma vez.

Ela não guarda estado, como o `walk`: quem guarda o atraso é quem desenha.

## O `slide` fica

Pergunta do roteiro: com o `walk`, ainda há quem precise do `slide` sozinho? Sim.

- A bancada do `diorama` (cena 3) anda no plano, sem chão.
- A arena o usa com movimento zero, para achar onde o gigante cabe perto do jogador.

Os dois dividem o mesmo laço por dentro, então manter o `slide` não custa uma segunda cópia.
