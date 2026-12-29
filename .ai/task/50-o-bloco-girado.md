# 50 - O bloco girado

- **Status:** done (0.31.0), visto em 2026-12-29
- **Categoria:** etapa 1 do [roteiro da rampa](../roteiro-rampa.md)
- **Aberta em:** 2026-12-29

A `collision3d` só conhecia caixa alinhada ao mapa. Entram o `Obb`, a caixa em qualquer giro, e o `Solids`, que junta as
duas listas de um lugar.

- **A conta é a mesma.** Visto de dentro, um bloco girado é uma caixa reta (`Turned.hpp`, interno).
- **Quem só tem caixa reta não muda uma linha:** uma lista de `Aabb` vira `Solids` sozinha. O robô da `arena` ficou
  idêntico, bit a bit, em mil partidas por fase.
- **O `walk` ainda não conhece o `Obb`.** É a etapa 2: rampa como chão.

## Como se provou

Um `Obb` sem giro, ou com 90 graus, responde como a `Aabb`, que já se confere por força bruta. E girar o mundo inteiro
gira a resposta junto. As duas coisas, em 4 mil casos cada, cobrem qualquer giro. Mais um passeio sorteado em 30 salas
tortas: ninguém entra em nada nem sai da sala.
