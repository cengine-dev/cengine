# 35 - sweep: a colisão de quem anda rápido

- **Status:** done (0.20.0), vista na cena 6 do `diorama` e usada na arena em 2026-12-28
- **Categoria:** Mecanismo 3D — etapa 1 do [roteiro dos projéteis](../roteiro-projeteis.md)
- **Aberta em:** 2026-12-28

## O problema

A 60 m/s, um tiro anda 1 metro por passo. Olhando só onde ele está no fim de cada
passo, uma parede de 2 cm nunca é vista. O `raycast` olha o caminho inteiro, mas
não tem espessura: a bola passa por uma fresta mais estreita do que ela.

## O que entrou

`sweep(caminho, raio, forma)`, contra caixa e contra cápsula. Responde quanto a
esfera andou, onde tocou e a normal.

## Decisões

- **Esfera, e não cápsula, no papel de quem anda.** Uma flecha é fina o bastante
  para ser a ponta dela. Quem anda em pé já tem o `slide`.
- **O mesmo `RayHit` do `raycast`.** Os campos querem dizer quase o mesmo, e com
  raio zero as duas respostas são iguais.
- **A quina da caixa é redonda.** Engordar a caixa por igual é mais barato, e pararia
  a bola no ar perto de uma quina que ela não toca.
- **Alvo que anda não tem função própria:** tira-se o movimento dele do da esfera. O
  cabeçalho mostra como, e a cena 6 usa.

## Como foi conferido

Contra amostragem por força bruta em 1.500 casos sorteados: onde ela para, a esfera
está a exatamente um raio da caixa, e quem não encosta não é parado.
