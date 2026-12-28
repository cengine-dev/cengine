# 38 - walk: chão e queda

- **Status:** done (0.23.0), vista na cena 12 do `diorama` em 2026-12-28
- **Categoria:** Mecanismo 3D — etapa 1 do [roteiro da altura](../roteiro-altura.md)
- **Aberta em:** 2026-12-28

## O problema

O `slide` anda em 3D, mas não sabe o que é chão. Quem quisesse cair teria de descobrir
sozinho se pousou, e a ponta redonda da cápsula subia em caixa baixa e escorregava em
qualquer beirada.

## O que entrou

`walk(cápsula, velocidade, dt, caixas)`. Responde quanto o corpo andou, que velocidade
vertical sobrou e se há chão sob os pés.

## Decisões

- **A engine não guarda nada, e a gravidade é do jogo.** Quem soma a queda a cada passo é
  ele, e a velocidade do impacto é a que ele passou.
- **Parede só empurra de lado, chão só segura por baixo.** É o que acaba com a subida por
  acidente. A forma continua a da cápsula: quem passa no `walk` passa no `contact`.
- **Na beirada, firme até o centro passar meio raio.** Com a cápsula inteira apoiando, o
  corpo pararia no ar ao lado do patamar; só com a ponta redonda, escorregaria assim que
  chegasse perto. Depois disso ele escorrega pela quina, sem salto. O meio raio
  foi aprovado na tela.
- **Entalado conta como chão.** Num vão mais estreito que o corpo, as duas quinas seguram.
- **O `slide` não muda.** Os dois dividem só o laço que empurra para fora
  (`src/PushOut.hpp`). Se ele ainda é preciso, a revisão do ciclo decide.

## Limites conhecidos

- Só a cápsula em pé, e só caixas.
- Degrau, por menor que seja, é parede: subir é a etapa 2.
