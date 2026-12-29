# 46 - Revisão do ciclo da luz e cor

- **Status:** done (casco 0.47.1), aprovada em 2026-12-29
- **Categoria:** etapa 5 do [roteiro da luz](../roteiro-luz.md)
- **Aberta em:** 2026-12-29

## O que entrou

- **Nada na `cengine`,** como previsto. Ela segue na 0.27.2.
- **No casco 0.47.1 deixaram de ser experimentais** o `mesh.hdr`, o `mesh.halo`, o `setHalo` e o
  `setAmbient` de duas cores. A arena usa os quatro.
- **O `setTone` continua experimental:** a arena ficou com o padrão, e só a cena 16 o ajusta.
- **A primeira ficha de uso,** no casco: [luz e cor](../../../platform-theforge-common/docs/luz-e-cor.md).
  Para que serve, como ligar, o que cada número muda, quanto custa e quando não usar.

## A pergunta do ciclo: o que passou a sobrar?

Três luzes da arena só eram tão fortes porque a tela as cortava
([task 17 da arena](../../../arena/.ai/task/17-revisao-da-luz.md)).

O resto está na [revisão do ADR 0004](../decisions/0004-evoluir-por-jogo-alvo.md) e na
[sétima revisão de saúde](../revisao-de-saude.md).
