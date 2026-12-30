# 53 - Revisão do ciclo da rampa

- **Status:** done (0.33.1), aprovada em 2026-12-30
- **Categoria:** etapa 5 do [roteiro da rampa](../roteiro-rampa.md)
- **Aberta em:** 2026-12-29

## O que entrou (0.33.1)

- **Nada mais é experimental** na `cengine`. A `arena` usa as quatro peças do ciclo.
- **A ficha de uso da [colisão](../../docs/colisao.md),** a peça mais usada da engine.
- **O mapa não anda mais passo a passo no meio de uma rampa.** O da ladeira foi de 305 para uns 250 ms. O mapa é o
  mesmo: 166 mil pontos comparados, nas cinco fases e em 40 lugares sorteados.

## O que o ciclo prometia

| | |
|---|---|
| muros tortos e rampas batem, deslizam e param tiros | sim |
| sobe e desce sem tremer, e não sobe a íngreme | sim. O dono jogou |
| as quatro fases antigas idênticas, bit a bit | sim, em mil partidas cada |
| vinte perseguidores numa ladeira vinda do Blender | sim, no pior passo 0,25 ms |
| o mapa barato de montar | **não de todo:** 250 ms na ladeira, contra 11 a 37 nas outras. É uma vez, ao abrir o jogo |

## Fica em aberto

- **O resto do tempo do mapa** está em achar onde o corpo cabe junto às encostas. Se uma fase maior incomodar ao abrir,
  é por ali.
- **A placa de vídeo do computador do dono parou às 22:05 de 2026-12-29,** na ladeira. O Windows anotou o evento 141, o
  mesmo que anota desde novembro, também fora dos jogos. Antes disso a placa levava 3,9 ms por quadro. Nada aponta para
  a fase, e isso não prova que ela não participe: se voltar a parar só ali, vale investigar.

O resto está na [revisão do ADR 0004](../decisions/0004-evoluir-por-jogo-alvo.md) e na
[nona revisão de saúde](../revisao-de-saude.md).
