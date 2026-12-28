# Roteiro dos projéteis

- **Aberto e fechado em:** 2026-12-28
- **Regra que o governa:** [ADR 0004](decisions/0004-evoluir-por-jogo-alvo.md)
- **Vale para:** `cengine`, `platform-theforge-common` (o casco), `diorama` e `arena`
- **Vem depois do:** [roteiro 3D](roteiro-3d.md), fechado

## O jogo-alvo: a arena, agora com tiros

- o jogador ganha uma **bola de fogo**: ilumina por onde passa, deixa rastro e
  explode;
- aparece um **arqueiro**, que atira flechas rápidas.

A flecha cobra velocidade e quantidade; a bola de fogo cobra luz, rastro e
explosão.

**É o suficiente quando tiver:**

- os dois tiros saindo da mão de quem atira, no quadro certo da animação;
- nenhum tiro atravessando parede ou corpo, em qualquer velocidade;
- a bola de fogo iluminando chão, paredes e corpos perto dela;
- dezenas de tiros na tela sem nenhum sumir.

**Não terá:** ricochete, curva por gravidade, tiro que persegue, luz pontual com
sombra, dano em área com obstáculo no meio. Pedido fora desta lista vai para depois.

## O que é da engine e o que é do jogo

Dano, dono do tiro, velocidade e o que acontece ao acertar são da arena. A engine
entrega o que está por baixo: onde ele para, como ilumina, como deixa rastro e como
muitos cabem num quadro.

## As etapas

| # | etapa | onde | fecha quando, no `diorama` | status |
|---|---|---|---|---|
| 1 | Colisão em movimento | `cengine` 35 | um tiro rápido não atravessa uma chapa fina nem um alvo que anda (cena 6) | **done** (2026-12-28) |
| 2 | Luz pontual | casco 27 | uma luz que anda clareia chão, paredes e corpos (cena 7) | **done** (2026-12-28) |
| 3 | Rastro, e sair da mão | casco 28 | um corpo animado solta da mão algo que deixa rastro (cena 8) | **done** (2026-12-28) |
| 4 | Muitos objetos | casco 17 | centenas de objetos iguais num quadro, com `dropped` em zero (cena 9) | **done** (2026-12-28) |
| 5 | A arena | `arena` | a lista acima está cumprida | **done** (2026-12-28) |

### 1. Colisão em movimento

`sweep`: o raio com espessura, contra caixa e contra cápsula. Detalhe na
[task 35](task/35-sweep.md).

### 2. Luz pontual

Posição, cor, força e alcance. Poucas por quadro, com um teto fixo. A pergunta que
ela abre é o que fazer quando passam do teto: descartar as mais fracas na tela, e
não as últimas pedidas.

### 3. Rastro, e sair da mão

As partículas só sabem explodir de uma vez; falta soltar aos poucos, seguindo algo.
E o tiro nasce onde a mão está NAQUELE quadro da animação: é o primeiro uso de
verdade do `attach`, que a arena não precisou.

### 4. Muitos objetos

A task 17 do casco, que esperava justamente isto: mais de ~50 objetos por quadro.
**Medir antes:** se só o teto incomodar, subir o teto resolve, e o desenho em lote
continua esperando.

### 5. A arena

Ao fechar, a mesma revisão do ciclo anterior: o que ela usou deixa de ser
experimental, e o que ninguém usou sai ou fica com a razão escrita.

## O que a arena mostrou que falta

Candidatos para o próximo ciclo, e não tarefas abertas:

| item | o que aconteceu |
|---|---|
| `sweep` contra uma lista de caixas | o laço "qual delas toca primeiro" foi escrito seis vezes, entre a arena e o `diorama`; o `slide` já recebe a lista |
| `Vec3` para `float[3]` | luz, partícula e rastro recebem `float[3]`, e a arena e o `diorama` têm a mesma função para converter |
| os tempos em dois lugares | a posição da mão agora é conferida ao gerar o modelo; os tempos do golpe ainda não |
| luz que atravessa parede | é o limite conhecido da luz pontual |

Continuam do roteiro 3D: o retângulo cheio no HUD (a barra de recarga são mais
quatro triângulos), o conversor de modelos no `diorama` e o `.vcxproj` copiado.

**A lista do jogo-alvo**, conferida: tiros da mão, nada atravessado e a luz da bola
de fogo, na arena. "Dezenas de tiros sem nenhum sumir" foi provado na cena 9, com
4000 objetos: a arena em si nunca tem tantos.
