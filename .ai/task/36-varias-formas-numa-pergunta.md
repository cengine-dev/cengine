# 36 - várias formas numa pergunta só

- **Status:** done (0.21.0), vista no `diorama` e na arena em 2026-12-28
- **Categoria:** Saúde do código — etapa 1 do [plano](../plano-de-saude.md)
- **Aberta em:** 2026-12-28

## O problema

"Qual destas caixas toca primeiro" era um laço escrito sete vezes fora da engine, e as
cópias já divergiam no empate: umas ficavam com a primeira caixa, outras com a última.

## O que entrou

- `raycast` e `sweep` contra `std::span<const Aabb>`.
- `math3d::inverse`, que morava dentro do `unproject`.
- `-Wall -Wextra` ao compilar a engine sozinha. A revisão dizia "nenhum aviso", e em
  Release havia dois: uma função sem uso na `camera3d`, que saiu, e um alarme falso na
  `Contact.cpp`, calado sem mudar o resultado.

## Decisões

- **No empate vale a primeira da lista**, por ser a mais fácil de prever.
- **Só caixas.** Contra corpos, o jogo precisa saber quem foi atingido e quem ignorar;
  esse laço continua dele.
- **A regra mora num lugar só** (`Nearest.hpp`, interno), e a `sweep` contra uma
  caixa, que compara quinze peças, usa a mesma.
