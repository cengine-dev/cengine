# 57 - Revisão do ciclo do chão que se move

- **Status:** done (0.37.0), aprovada em 2026-12-30
- **Categoria:** etapa 5 do [roteiro do chão que se move](../roteiro-chao-que-se-move.md)
- **Aberta em:** 2026-12-30

## O que entrou (0.37.0)

- **`carryOrStop`:** todos os corpos de uma vez, com blocos que param. O laço estava escrito três vezes, na `arena` e em
  duas cenas do `diorama`. Com ele, o fosso saiu idêntico ao que o dono jogou, em mil partidas.
- **Nada mais é experimental** na `cengine`: a `arena` usa o `carry` e o `refresh`.
- **As fichas** da [colisão](../../docs/colisao.md) e da [navegação](../../docs/navegacao.md) ganharam o que se move.
- **Os testes do `diorama`** foram de 77 para 6 segundos: ele se construía sem otimização.

## O que o ciclo prometia

| | |
|---|---|
| parado no elevador ou na plataforma, vai junto sem tremer | sim. O dono jogou |
| a porta empurra, e nunca atravessa | sim |
| quem não tem para onde ir é avisado, e o jogo decide | sim. Na `arena`, o bloco para |
| com a ponte recolhida, os inimigos dão a volta | sim, também com vinte |
| a troca do caminho não dá tranco | sim: 5.765 quadros no fosso, e o único acima de 25 ms foi com a janela sem foco |
| as cinco fases antigas idênticas, bit a bit | sim, em mil partidas cada |

## Fica em aberto

- **Refazer o mapa perto de rampa íngreme** leva até 27 ms por tamanho de corpo. Quem precisar divide o trabalho em
  quadros, ou guarda as duas versões prontas.
- **Bloco que gira enquanto anda,** e **inimigo que chama o elevador:** ficaram fora de propósito.
