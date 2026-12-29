# 51 - Andar na rampa

- **Status:** done (0.32.0), visto em 2026-12-29
- **Categoria:** etapa 2 do [roteiro da rampa](../roteiro-rampa.md)
- **Aberta em:** 2026-12-29

O `walk` aceita blocos girados. Até `maxSlope`, 45 graus de padrão, são chão. Acima, parede.

- **A caixa reta segue pelas contas de antes.** O robô da `arena` ficou idêntico, bit a bit, em mil partidas por fase.
- **Num bloco girado, o chão é onde a ponta redonda se apoia,** descendo na vertical. A altura é contínua no pé, no meio
  e no topo da rampa, e no fundo de um vale.
- **Quem chega a uma caixa reta pela rampa rola pela quina dela.** Pela regra das escadas, em que o miolo já apoia, daria
  um tranco de até 5 cm no topo de toda rampa.
- **`Walk::stepped`:** quanto da altura veio de degrau. O `stepLag` com a altura toda desenharia o corpo uns 20 cm
  dentro de uma rampa de 30 graus. A `arena` ainda passa a altura toda, e tem de trocar na etapa 4.
- **Os pés ficam um pouco acima da rampa:** 6 cm a 30 graus, num corpo de 0,4 m de raio.

## Como se provou

Rampas de 5 a 45 graus, em quatro direções, com e sem degrau. Do chão ao patamar e de volta, sem salto maior que o da
inclinação. E 60 lugares sorteados, com 12 rampas de 5 a 60 graus e 6 caixas cada: ninguém entra em nada, e quem para
fica parado.
