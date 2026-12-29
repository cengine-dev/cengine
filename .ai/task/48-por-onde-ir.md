# 48 - Por onde ir

- **Status:** done, visto em 2026-12-29 (0.29.0)
- **Categoria:** Mecanismo 3D — etapa 3 do [roteiro da navegação](../roteiro-navegacao.md)
- **Aberta em:** 2026-12-29

## O que entrou

`NavMap::path(de, até)` devolve os pontos por onde ir e se chega mesmo (`reaches`). Sem como chegar, o último ponto é
o lugar mais perto do destino. Se quem parte está no ar ou fora do mundo, vem vazio.

É uma busca A* pela grade, e o resultado é esticado: de cada ponto, o mais longe que se vê em linha reta.

## Como se conferiu

O corpo anda de verdade, pelo `walk`, com gravidade.

- **Nas quatro fases da arena,** 1.200 trajetos sorteados por semente, em duas sementes: todos chegaram. Os
  mesmos trajetos com o `Caminho` de hoje falharam 6 vezes, na torre. O comprimento é o mesmo, com diferença de 0,2%, e
  na torre 5% menor.
- **Em mundos sorteados e entulhados,** 5.235 trajetos: seguindo o caminho todos chegaram, e perguntando a cada
  passo 7 não.

## O custo (máquina do dono)

Mapa de 40 x 40 m, 20 corpos. A média por quadro, em ms:

| Caixas | Célula | Uma pergunta, média e pior | Todos a cada quadro | Cada um 5 vezes por segundo |
|---|---|---|---|---|
| 40 | 0,2 m | 0,13 e 1,11 | 2,6 | 0,22 |
| 100 | 0,2 m | 0,19 e 0,93 | 3,7 | 0,31 |
| 200 | 0,2 m | 0,31 e 1,37 | 6,2 | 0,52 |
| 200 | 0,3 m | 0,14 e 0,52 | 2,7 | 0,23 |

Nas fases da arena, uma pergunta leva de 0,01 a 0,07 em média, e 0,51 na pior. Na cena 17, com 20 perseguidores, o
pior passo de cada segundo fica em 0,11 em média, e o pior de todos foi 0,25.

O teto do roteiro era 0,5 ms por quadro com 20 inimigos em 40 x 40 m. **Perguntando a cada quadro ele estoura; cinco
vezes por segundo, cada um na sua vez, a média fica dentro,** menos no caso mais cheio com célula de 0,2 m, que passa
por pouco (0,52). Um quadro isolado ainda pode passar, porque uma pergunta longa sozinha custa mais de 1 ms. Por isso não entrou a busca dividida entre os que perseguem o
mesmo alvo: se um jogo precisar, ela cabe depois sem mudar o que existe.

## O que se aprendeu

- **Ir e voltar entre duas células.** Partindo sempre da mais perto, uma mandava para a outra. Parte-se da vizinha que
  dá o menor caminho contando de onde o corpo está.
- **A reta se confere de onde o corpo está,** e não do centro da célula.
- **Passar rente a uma beirada custa o triplo:** só se vai por ali quando não há volta perto.
