# 37 - a engine se descreve

- **Status:** done (0.22.0), vista no `diorama` e na arena em 2026-12-28
- **Categoria:** Saúde do código — etapa 6 do [plano](../plano-de-saude.md)
- **Aberta em:** 2026-12-28

## O problema

O `diorama` e a arena listavam à mão dez `.cpp` da engine cada um. Um arquivo novo num
módulo quebrava o link dos dois até alguém editar os dois.

## O que entrou

O `cengine.props`, na raiz: cada módulo se liga por uma propriedade
(`CengineCollision3D`, por exemplo) e traz os `.cpp`, a pasta de inclusão e os módulos
de que depende.

## Decisões

- **Curinga nos `.cpp`.** Uma lista explícita só mudaria a edição de lugar. O CMake
  continua explícito, e é ele que a suíte usa.
- **Um teste lê o `.props`** e falha se um módulo não estiver nele.
- **Os jogos antigos não mudam.** A task 30 continua fechada para eles; quem não importa
  o arquivo não o vê.
