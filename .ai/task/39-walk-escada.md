# 39 - walk: escada

- **Status:** done (0.24.0), vista na cena 12 do `diorama` em 2026-12-28
- **Categoria:** Mecanismo 3D — etapa 2 do [roteiro da altura](../roteiro-altura.md)
- **Aberta em:** 2026-12-28

## O problema

Com a [task 38](38-walk.md), qualquer caixa mais alta que o chão era parede, até um degrau
de 1 cm. E descendo uma escada, o corpo cairia um pouco a cada piso.

## O que entrou

O último argumento do `walk`, `stepHeight`: a altura do degrau que se vence andando, para
cima ou para baixo.

## Decisões

- **O corpo passa por cima da quina, e não salta.** Perto de um degrau, a ponta redonda se
  apoia na quina dele, e a altura acompanha a curva. O corpo nunca entra na caixa, e a
  altura muda ao longo de alguns quadros, e não num só.
- **A quina só segura quando há um piso logo abaixo.** Sem isso, a beirada de um patamar
  alto seguraria o corpo pela pontinha.
- **Só quem está no chão sobe.** Quem cai ao lado de um patamar não é puxado para cima dele.
- **Se não cabe em cima, é parede.** Teto baixo ou parede logo depois do degrau barram.
- **Quem suaviza é o desenho.** A posição é a da colisão; a cena 12 mostra com e sem.

## Limites conhecidos

- O degrau é medido a partir do piso em que se está. Pisos mais curtos que meio raio
  podem barrar a subida.
