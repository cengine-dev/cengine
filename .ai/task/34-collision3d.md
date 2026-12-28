# 34 - collision3d: esfera, caixa, cápsula, raio e o deslize na parede

- **Status:** done (0.18.0), vista no `diorama` em 2026-12-27; estável desde a 0.19.0, menos o que o cabeçalho diz
- **Categoria:** Mecanismo 3D — etapa 3 do [roteiro](../roteiro-3d.md)
- **Aberta em:** 2026-12-27

## O que entrou

| função | responde |
|---|---|
| `contact(a, b)` | se tocam? por onde separar, e quanto? |
| `raycast(raio, forma)` | onde o raio acerta primeiro? |
| `slide(cápsula, deslocamento, caixas)` | quanto deste passo coube? |

## Decisões

- **Encostar conta, em todas as formas.** O módulo nasce com uma regra só para a
  borda. A task 31, do `collision2d`, continua aberta: lá há jogos congelados que
  dependem do comportamento atual.
- **A esfera é uma cápsula de comprimento zero.** Uma conta só, e a regra da borda
  não tem como divergir entre as formas.
- **O deslize é da engine, e não do jogo.** Jogador e inimigo precisam dele igual,
  e não há vocabulário de jogo ali. O que o jogo decide é a velocidade e o que
  bloqueia quem.
- **Nunca atravessa.** O passo é menor que o raio, e o que não couber para no
  último lugar bom.

## Limites conhecidos

- `slide` só desvia de caixas. Corpo contra corpo é `contact(cápsula, cápsula)`, e
  o jogo decide quem empurra quem.
- Contra uma caixa mais baixa que o raio, a cápsula sobe nela. A arena é plana:
  basta usar obstáculos mais altos que o raio.

## Como foi conferido

Contato e raio batem com amostragem por força bruta em milhares de casos
sorteados. O deslize faz 5.000 passos numa arena com 24 caixas sem terminar dentro
de nenhuma nem sair dela.
