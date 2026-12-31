# 65 - Só o que se vê

- **Status:** done (0.43.0), visto em 2026-12-31
- **Categoria:** etapa 4 do [roteiro da primeira pessoa](../roteiro-primeira-pessoa.md)
- **Aberta em:** 2026-12-31

## O que entra (0.43.0)

O `math3d/Bounds.hpp`: uma esfera em volta de um corpo, os seis planos de uma câmera, e a pergunta "ela aparece?".

- **Pode errar para o lado de desenhar a mais**, perto de um canto. Nunca para o de esconder quem aparece.
- **A sombra é outra conta.** Quem está entre a luz e o lugar faz sombra nele, por mais longe que esteja: a
  `openTowardViewer` tira o plano de perto.
- Mora no `math3d`, e não no `camera3d`, porque o casco já usa o primeiro e não obriga ninguém a ligar o segundo.

## Como se confere

Quatro mil câmeras e esferas sorteadas: de nenhuma esfera descartada um ponto cai na tela, pela conta direta. O mesmo para a
luz. E quatro mil contas não bastariam se nada fosse descartado, então o teste também exige que mais de mil fiquem de fora.
