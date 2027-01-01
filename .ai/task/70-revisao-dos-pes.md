# 70 - Revisão do ciclo dos pés na ladeira

- **Status:** done, aprovada em 2027-01-01
- **Categoria:** etapa 5 do [roteiro dos pés na ladeira](../roteiro-pes-na-ladeira.md)
- **Aberta em:** 2026-12-31

## O que entrou (0.47.0)

- **Deixam de ser experimentais** o `bend` e o `Feet`, e no casco o `bendLimb`, o `rotateJoint` e o `plantFeet`: a `arena` os usa.
  Nada mais é, na `cengine`. No casco sobra o `setTone`.
- **A ficha dos [pés no chão](../../docs/pes-no-chao.md).**

## Saúde do código

- **As cópias não cresceram** na `cengine` (2,5%), no casco (8,3%) nem na `arena` (3,7%). O `diorama` está em 31,5%: são duas
  cenas novas, e cada uma se lê sozinha.
- **Duas contas viraram função,** e a ferramenta de cópias não as via, por terem outros nomes: o giro entre duas direções
  (`fromTo`, escrito em cinco lugares) e o giro ao contrário (`inverse`, em três).
- **O encaixe entre a animação e os pés** existe uma vez só, no casco. A cena 23 tinha o seu, e a `arena` ia ter outro.

## O que o ciclo prometia

| | |
|---|---|
| parado, nenhum pé fora do chão mais de 2 cm | sim, em lugares sorteados das sete fases. Fora disso, só quem encosta num barranco, que é parede, e 4 pés em 1.200 na quina dos blocos do fosso |
| andando, quem apoia toca e quem avança passa por cima | sim. Descendo escada sem parar, 5% do tempo o pé pousa com folga |
| o corpo baixa sem tranco | sim, visto pelo dono |
| o golpe, o fogo e a flecha saem de onde saíam | sim, nas regras. A mão que se vê desce com o corpo |
| no plano, nada muda | sim |
| vinte corpos abaixo de 0,3 ms | sim: 0,07 na fase mais cara |
| as sete fases idênticas no robô, bit a bit | sim, em mil partidas cada |

## Fica em aberto

- **A trava na sombra** apareceu mais uma vez no teste, na fase 5: a nona lida, e as nove nesse passe. Segue na
  [task 50 do casco](../../../platform-theforge-common/.ai/task/50-a-trava-na-sombra.md).
- **O pé pode deslizar** para a frente ou para trás. Prendê-lo ao lugar é outro ciclo.
