# 62 - Rente a uma face íngreme

- **Status:** done (0.41.1), visto em 2026-12-30
- **Roteiro do terreno:** achado na etapa 5, no vale da arena

- **O corpo parava 5 mm no ar.** Ao acompanhar o chão rente a uma face íngreme, cada empurrão dela o leva para onde o
  chão é um pouco mais baixo. O `walk` corrigia isso três vezes e parava. No terreno, agora são até 16. Fora dele nada
  muda.
- **Por que importava:** perguntado sem gravidade, o `walk` respondia que não havia chão. A arena usa essa pergunta para
  ninguém andar para fora de uma beirada, e o inimigo ficava preso.
- **O que não serviu:** dar por apoiado quem está até meio raio acima do terreno. Prendia menos ainda, mas quem está no ar
  passava a estar no chão, e o elevador do diorama pegava de volta um corpo que já tinha soltado.
- **O `NavMap` ignora o bloco enterrado.** Um piso de segurança embaixo do terreno tirava o atalho do terreno aberto em
  todo o mapa: num vale de 40 x 40 m, 1.011 ms viraram 540.

A meta do roteiro, 150 ms para 40 x 40 m, só se cumpre no terreno sem nada em cima. Com muros, pedras e tochas, são 540.
