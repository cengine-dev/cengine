# 66 - Revisão do ciclo da primeira pessoa

- **Status:** done (0.43.1), aprovada em 2026-12-31
- **Categoria:** etapa 6 do [roteiro da primeira pessoa](../roteiro-primeira-pessoa.md)
- **Aberta em:** 2026-12-31

## O que entrou (0.43.1)

- **Deixam de ser experimentais** o `Look`, as letras seguradas, o ponteiro preso e o `Bounds.hpp`: a `arena` e o casco os
  usam. Nada mais é, na `cengine`.
- **A ficha da [primeira pessoa](../../docs/primeira-pessoa.md).** No casco, a da
  [sombra](../../../platform-theforge-common/docs/sombra.md) e a de
  [quando algo dá errado](../../../platform-theforge-common/docs/quando-algo-da-errado.md).

## Saúde do código

- **As cópias não cresceram** na `cengine` (2,6%), no casco (8,4%) nem na `arena` (3,8%). O `diorama` está em 30,3%: é a
  cena nova, e cada uma se lê sozinha.
- **Uma cópia a menos no casco:** o registro da trava e a conferência pediam as ferramentas do Direct3D com o mesmo trecho.
- **Uma já tinha saído durante o ciclo:** os seis planos da câmera, que a escolha das luzes calculava por conta própria,
  vêm agora do `Bounds.hpp`.
- **Duas repetições ficam, e estão na ficha:** virar a vista com o mouse, e pôr a sombra de perto à frente de quem olha.
  Aparecem na cena 21 e na `arena`, têm uma linha cada, e os números são de cada jogo.

## O que o ciclo prometia

| | |
|---|---|
| o mouse gira a vista na hora, sem tranco nem limite | sim, visto pelo dono |
| andar de lado e para trás não muda para onde se olha | sim |
| o golpe e o fogo saem para onde se olha | sim |
| subir escada, ladeira e morro sem tremer | sim, com o `stepLag` |
| sombra nítida ao pé e presente até o fundo do vale | sim, com dois mapas |
| a placa abaixo de 6 ms em todas as fases | sim, em média: 5,5 na mais pesada. O pior quadro foi de 7,4 |
| ESC, ou sair da janela, solta o mouse sempre | sim |
| de cima, as sete fases idênticas no robô, bit a bit | sim, em mil partidas cada |
| a trava diz o que a placa fazia | sim, e já falou em oito quedas |

## Fica em aberto

- **A trava na sombra.** As oito quedas lidas foram no passe de sombra. Os nossos comandos são válidos, e a causa segue em
  busca na [task 50 do casco](../../../platform-theforge-common/.ai/task/50-a-trava-na-sombra.md).
- **A sombra do próprio corpo** não aparece pelos olhos.
- **ESC solta o mouse, mas a luta não para.**
- **Por cima dos muros baixos** da cripta e do vale vê-se a cor de fundo. Céu e paredes altas são outro ciclo.
