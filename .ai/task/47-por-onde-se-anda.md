# 47 - Por onde se anda

- **Status:** done (0.28.0), conferida na cena 17 em 2026-12-29
- **Categoria:** Mecanismo 3D — etapa 2 do [roteiro da navegação](../roteiro-navegacao.md)
- **Aberta em:** 2026-12-29

## O que entrou

O módulo `cengine::navigation3d`, com o `NavMap`: dadas as caixas e as medidas do corpo, diz onde ele fica em pé
(`spots`), quais lugares se ligam (`neighbours`, `island`) e em qual deles alguém está (`nearest`).

Ninguém declara escada nem patamar. Nas quatro fases da arena, todos os portões e o lugar onde se nasce saíram na
mesma ilha, a torre inclusive.

**Nenhuma conta de colisão é refeita.** Quem diz se cabe é o `contact`, e quem diz se passa é o `walk`, andando em
passos curtos de um lugar ao outro.

## O custo de montar (máquina do dono, célula de 0,2 m)

| lugar | caixas | lugares | tempo |
|---|---|---|---|
| fases da arena | 10 a 31 | 7 a 13 mil | 12 a 39 ms |
| 40 x 40 m | 201 | 38 mil | cerca de 175 ms |

É para fazer ao abrir a fase, e não durante a luta. **Para a etapa 4:** a troca de fase da arena leva hoje uns 20 ms.

## O que os sorteios acharam

- O `walk` diz "no chão" até para um corpo entalado sob uma laje. Por isso o `contact`.
- Conferir a passagem num passo comprido salta um ponto sem apoio. Por isso os passos curtos.
- Numa fresta só se entra escorregando. Exigir linha reta fazia dela uma ilha, e quem parasse ali seria
  inalcançável: o defeito da quina, de novo.
- Dois lugares na mesma célula, a menos de um degrau um do outro, são o mesmo. Um deles ficava isolado.

## Limites conhecidos

- Uma sobra mais estreita que a célula pode escapar.
- Rolando na quina de um degrau, o lugar mais perto pode ser de outra ilha: 63 vezes em 675 mil passos, em mundos
  entulhados de propósito. Nenhuma no labirinto do `diorama`.
