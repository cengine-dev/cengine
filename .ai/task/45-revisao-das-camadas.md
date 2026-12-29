# 45 - Revisão do ciclo da animação em camadas

- **Status:** done (casco 0.44.1), aprovada em 2026-12-29
- **Categoria:** etapa 5 do [roteiro das camadas](../roteiro-camadas.md)
- **Aberta em:** 2026-12-29

## O que entrou

- **Nada na `cengine`,** como previsto. Ela segue na 0.27.2.
- **No casco 0.44.1, a camada e o `PassoDoCorpo` deixaram de ser experimentais.** A arena usou os dois
  sem pedir mudança.

## A pergunta do ciclo: os inimigos ganhariam com isto?

**Sim, como um inimigo novo,** e fica para quando a arena pedir
([task 15 da arena](../../../arena/.ai/task/15-revisao-das-camadas.md)).

## Continua no casco

O `PassoDoCorpo` é só conta, e poderia morar na `cengine`. **Fica** porque a resposta dele só serve
para quem torce uma camada, e isso é do casco. Sobe se algo sem o The-Forge precisar dela.

O resto está na [revisão do ADR 0004](../decisions/0004-evoluir-por-jogo-alvo.md) e na
[sexta revisão de saúde](../revisao-de-saude.md).
