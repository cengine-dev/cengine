# 43 - De onde vem o som

- **Status:** in-progress — a conta está pronta (0.27.0), e falta quem a use
- **Categoria:** Mecanismo 3D — etapa 1 do [roteiro do som](../roteiro-som.md)
- **Aberta em:** 2026-12-29

## O que entrou

O módulo `cengine::audio3d`, com uma função: `hear(quem ouve, o som)` devolve volume e lado.

- **O volume** é cheio até `near` e chega a zero em `range`, sem degrau em nenhum dos dois. Na
  metade do caminho sobra um quarto. Não é a lei da física, em que o som nunca acaba: aqui um
  som que não se ouve pode deixar de tocar.
- **O lado** muda aos poucos perto de quem ouve. Pela direção pura, um som debaixo dos pés
  pularia de um ouvido ao outro a cada passo.
- **A altura** conta na distância e não tem lado.

## Por que um módulo novo

O `cengine::audio` é a porta dos jogos 2D, só cabeçalho e sem dependência. A conta precisa da
`math3d`, que eles não têm no caminho.

## O que fica para a etapa 2

Transformar o lado em volume de cada alto-falante. É do casco, que sabe quantos há.
