# 64 - Olhar em volta

- **Status:** done (0.42.0), visto em 2026-12-31
- **Categoria:** etapa 2 do [roteiro da primeira pessoa](../roteiro-primeira-pessoa.md)
- **Aberta em:** 2026-12-30

## O que entra (0.42.0)

- **`camera3d`: a `Look`**, a câmera nos olhos. `turned` vira a cabeça e para antes de ela virar de ponta-cabeça, `forward` diz
  para onde se olha, e `heading` transforma o passo pedido em direção no mundo.
- **`input`: letras e números segurados** no `Keyboard`, para o WASD.
- **`input`: o ponteiro preso** no `Mouse`. A cena pede, e a plataforma decide quando pode. Ela sabe do foco, a engine não.

A velocidade do mouse não está aqui: é do jogo.

## Como se confere

A `Look` posta no lugar da `Orbit`, virada para o mesmo lado, dá a mesma matriz em 25 posições, também a prumo.
