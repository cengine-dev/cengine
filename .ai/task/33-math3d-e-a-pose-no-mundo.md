# 33 - math3d: a pose de um objeto no mundo, e como prender um ao outro

- **Status:** done (0.18.0), vista no `diorama` em 2026-12-27; estável desde a 0.19.0, menos o que o cabeçalho diz
- **Categoria:** Mecanismo 3D — etapa 2 do [roteiro](../roteiro-3d.md)
- **Aberta em:** 2026-12-27

## O que entrou

- `Vec3`, `Quat` e `Mat4`, compartilhados por câmera, mundo e colisão;
- `Transform` (posição, rotação, escala), `matrix()` e `attach()`.

## Decisões

- **Um módulo próprio para os tipos.** O `Vec3` e o `Mat4` moravam na `camera3d`.
  A colisão precisaria de outro `Vec3`, e o jogo converteria entre os dois para
  sempre. `camera3d::Vec3`, `Mat4` e `multiply` continuam existindo como nomes.
- **O pai entra como matriz.** Assim um objeto se prende a qualquer coisa,
  inclusive a uma junta de esqueleto. E escala desigual no pai com filho girado
  dá um objeto torto, que posição, rotação e escala não conseguem descrever.
- **Sem grafo de cena.** Prender é uma conta que o jogo faz quando quer.

## A parte C da task 32

A ponte entre os dois `Mat4` foi para o casco (`ForgeMatriz.h`, 0.26.0). É uma
função só, e não uma versão de cada `draw` e `setCamera`. As partes A e B
continuam abertas.

## Consequência fora daqui

A escala desigual revelou que o shader do casco torcia a normal. Corrigido lá, na
mesma versão.
