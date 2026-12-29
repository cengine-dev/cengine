# 44 - Revisão do ciclo do som

- **Status:** done (0.27.2), conferida na arena e no `diorama` em 2026-12-29
- **Categoria:** etapa 5 do [roteiro do som](../roteiro-som.md)
- **Aberta em:** 2026-12-29

## O que entrou

- **`audio3d` deixou de ser experimental** (0.27.2), e no casco 0.42.1, os sons que se repetem.

## A pergunta do ciclo: a porta `audio::Player` e a `audio3d` viram uma só?

**Não.** Elas mudam por razões diferentes.

- **A porta é um pedido, e a `audio3d` é uma conta.** Uma tem `virtual` e nenhuma dependência; a
  outra precisa da `math3d`, que os 13 jogos 2D não têm no caminho.
- **Pôr volume e lado na porta** obrigaria toda implementação dela a mudar.
- **A arena não sentiu falta.** A cena usa o `AudioPlayer` direto, e a parte com regras, quando a
  música e as tochas começam e param, é um `template` que os testes rodam com um tocador de mentira.

## Fica na arena

A **partitura em texto** e o `SomDeFundo` têm um uso só. Sobem se outro jogo quiser música.

O resto está na [revisão do ADR 0004](../decisions/0004-evoluir-por-jogo-alvo.md) e na
[quinta revisão de saúde](../revisao-de-saude.md).
