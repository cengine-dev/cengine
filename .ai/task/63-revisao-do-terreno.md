# 63 - Revisão do ciclo do terreno

- **Status:** done (0.41.2), aprovada em 2026-12-30
- **Categoria:** etapa 6 do [roteiro do terreno](../roteiro-terreno.md)
- **Aberta em:** 2026-12-30

## O que entrou (0.41.2)

- **Quem escorregava pelo penhasco entrava na quina.** Muito perto da ponta de uma aresta, nem a aresta nem o ponto
  respondiam. Em 1,5 milhão de passos sorteados no penhasco do vale, 22 entravam mais de 2 mm, e o pior, 4 cm. Agora é 1,
  de 2,3 mm. No robô, o pior do vale foi de 2,7 cm para 2,8 mm.
- **O `Terrain` deixa de ser experimental:** a `arena` o usa. Nada mais é, na `cengine`.
- **A ficha da [colisão](../../docs/colisao.md)** ganhou o terreno, e a da [navegação](../../docs/navegacao.md), o custo do vale.

## Saúde do código

- **As cópias não cresceram** na `cengine` (2,5%), e caíram na `arena` (de 4,1 para 3,8%). No `diorama` foram de 29,2 para
  30%: é a cena nova, com a entrada e os textos que toda cena tem. Fica assim, porque cada cena se lê sozinha.
- **As paredes de um lugar** estavam escritas três vezes nos scripts da `arena`: na cripta, no vale e na peça que a ladeira
  e o fosso usam. Agora são uma, a `Obra.cercar`. O conserto dos cantos, feito só na peça comum, faltava na cripta.

## O que o ciclo prometia

| | |
|---|---|
| sobe e desce sem tremer nem sair do chão | sim: nenhum passo no ar, em nove tamanhos de terreno e de casa |
| pisa no que se vê | sim: o desenho e a colisão saem das mesmas alturas |
| encosta íngreme barra, e quem cai nela escorrega | sim |
| os tiros param no morro, e quem está atrás não é visto | sim |
| vinte inimigos perseguem por cima e em volta | sim, na cena 17 |
| o custo de andar não cresce com o tamanho | sim: 1,5 milésimo de milissegundo, com 20 ou com 160 m |
| as seis fases antigas idênticas, bit a bit | sim, em mil partidas cada |

## Fica em aberto

- **Montar o mapa do vale leva 540 ms,** e a meta era 150. Só o morro sem nada em cima a cumpre. Na `arena` não se sente:
  os mapas se montam ao mesmo tempo, ao abrir, em 0,64 s. Se um lugar maior pedir, é aqui que se mexe.
- **Uma passagem mais estreita que o corpo,** entre uma parede e uma face íngreme, pode faltar no mapa.
- **Nada liga dois lugares que só se alcançam caindo.**
