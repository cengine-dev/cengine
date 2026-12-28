# Roteiro da altura

- **Escrito em:** 2026-12-28
- **Estado:** fechado em 2026-12-28; aprovado no mesmo dia, com as quatro recomendações
- **Regra que o governa:** [ADR 0004](decisions/0004-evoluir-por-jogo-alvo.md), com a Emenda 1
- **Vale para:** `cengine`, `platform-theforge-common` (o casco), `diorama` e `arena`
- **Vem depois do:** [roteiro das fases](roteiro-fases.md), fechado

## O jogo-alvo: a arena, com uma quarta fase em dois níveis

**A torre:** um pátio embaixo, um patamar alto no fundo e escadas entre os dois.
Arqueiros atiram lá de cima. O jogador sobe para alcançá-los, e quem passa da beirada
cai.

**É o suficiente quando tiver:**

- subir e descer escada andando, sem apertar nada e sem a imagem tremer;
- cair da beirada, tanto o jogador quanto os inimigos, inclusive empurrado por um golpe;
- inimigos que sobem e descem atrás do jogador, sem ficar presos;
- flecha e bola de fogo de um nível para o outro;
- golpe de espada que não alcança quem está no outro nível;
- as três fases de hoje jogando como antes.

**Não terá:** pulo, rampa inclinada, escalada, plataforma que se move, ponte com
passagem por baixo, terreno irregular, física de objetos. Pedido fora desta lista vai
para depois.

## O que é da engine e o que é do jogo

A engine responde: **dado este corpo, esta velocidade e estas caixas, onde ele para, e
está no chão?** Quanto vale a gravidade, que altura de degrau ele vence, se a queda
machuca e quem sobe onde são da arena.

**Achar caminho continua no jogo.** Colocá-lo na engine é um veto antigo, e um segundo
nível não é argumento novo.

## De onde partimos (`cengine` 0.22.0, casco 0.38.0)

| | situação |
|---|---|
| formas | cápsula, caixa e raio, já em 3D |
| `slide` | desliza em 3D, mas **não conhece chão nem gravidade**, e está escrito nele |
| degrau baixo | a ponta redonda da cápsula sobe **por acidente** em caixa mais baixa que o raio (0,4 m na arena) |
| descer sobre algo | o `sweep` da esfera já responde: um corpo em pé que cai toca primeiro com a ponta de baixo |
| arena | põe a altura em zero a cada passo, e o chão é só desenho: não existe na colisão |
| caminho dos inimigos | feito no plano, com uma altura fixa |
| tiros | voam na horizontal, sem mirar para cima nem para baixo |
| câmera e sombra | aceitam qualquer altura; nunca foram vistas assim |

**O casco talvez não mude neste ciclo**, como a `cengine` não mudou no anterior.

## As etapas

| # | etapa | onde | fecha quando |
|---|---|---|---|
| 1 | Chão e queda (**feita**, 0.23.0) | `cengine` | um corpo cai, pousa e anda até a beirada (cena 12, nova) |
| 2 | Escada (**feita**, 0.24.0) | `cengine` | sobe e desce degraus sem tremer nem flutuar (cena 12) |
| 3 | A arena tem chão (**feita**) | `arena` | as três fases de hoje, iguais, sobre um chão de verdade |
| 4 | Dois níveis nas regras (**feita**, só testes e robô) | `arena` | inimigos, tiros e golpes entendem altura |
| 5 | A torre (**feita**) | `arena` | a lista do jogo-alvo está cumprida |
| 6 | Revisão (**feita**, 0.25.0) | todos | API experimental decidida, revisão de saúde repetida |

Cada etapa que mexe na engine é uma versão, e a seguinte só começa depois de conferida na
tela.

### 1. Chão e queda

Uma função que move um corpo com a velocidade dele, inclusive a de queda, e devolve
**onde parou, com que velocidade ficou e se está no chão**. A engine não guarda estado: quem
guarda a velocidade é o jogo, como já faz com a posição.

- O chão é uma caixa como as outras. Não há um "chão especial" em altura zero.
- Bater a cabeça zera a subida; pousar zera a queda e diz a que velocidade foi.
- Cair muito rápido não atravessa chão fino, como o `slide` já garante nas paredes.
- `slide` fica como está: a bancada e outros usos no plano continuam com ele.

**A decidir na etapa, com a cena aberta:** a ponta da cápsula é redonda, e na beirada o
corpo desceria aos poucos, como quem escorrega. Um personagem costuma ficar firme até sair.

### 2. Escada

- Sobe sozinho um degrau até a altura que o jogo disser; mais alto que isso é parede.
- Só sobe se couber em cima: teto baixo ou parede logo atrás barram.
- Descendo, o corpo **acompanha** o degrau, em vez de cair um pouco a cada um.
- Some a subida por acidente em caixa baixa: quem manda é a altura do degrau.

**O tremor:** degrau por degrau, a altura muda aos saltos. A posição da colisão fica exata,
e quem suaviza é o desenho. A cena mostra os dois, lado a lado, para escolher quanto.

### 3. A arena tem chão

As fases ganham o chão como caixa, e os corpos passam a andar pela função nova. **Só
trocar o que está por baixo:** nenhuma regra muda.

**Como se confere:** o robô joga 200 partidas em cada fase, antes e depois. O ideal é sair
idêntico, bit a bit. Se o arredondamento da função nova impedir, as vitórias têm de ficar
perto, e a diferença se explica antes de seguir.

### 4. Dois níveis nas regras

Testado sem tela, numa fase pequena só dos testes:

- **caminho:** os pontos ganham altura, e as escadas ligam um nível ao outro;
- **tiro:** mira na altura do alvo; a beirada do patamar tapa, como uma parede;
- **golpe:** só alcança quem está em altura parecida;
- **corpos:** um não fica em pé na cabeça do outro;
- **queda:** o empurrão de um golpe pode jogar alguém da beirada.

### 5. A torre

A quarta fase, depois da muralha. **O lado alto fica no fundo**, longe da câmera: ao
contrário, o patamar taparia quem está embaixo. A câmera acompanha a altura do jogador, e
a sombra tem de alcançar os dois níveis.

### 6. Revisão

A de sempre: o que nasceu aqui deixa de ser experimental ou sai, e a de saúde se repete. Uma
pergunta a mais: com esta função, **ainda há quem precise do `slide` sozinho?**

## O que pode dar errado

- **Virar um motor de física.** Não há massa, atrito nem objetos que se empurram: é um
  personagem que anda. Se a arena pedir mais, é outra conversa.
- **O caminho dos inimigos** é a parte mais arriscada: hoje ele é todo no plano. Por isso
  tem etapa própria, sem tela e com robô, antes da fase bonita.
- **Corpo preso em quina de degrau.** Testes com escadas sorteadas, como o `slide` já tem
  com paredes sorteadas.
- **O gigante na escada.** Ele é largo e não estará nesta fase. Se um dia subir, a escada
  precisa caber nele.

## Decidido pelo dono em 2026-12-28

1. **Sem pulo.** Recomendo deixar fora: os inimigos também precisariam pular, e a fase não
   precisa disso. A função da etapa 1 já aceita velocidade para cima, então o pulo cabe
   depois sem refazer nada.
2. **Escada sim, rampa não.** Escada se faz com as caixas de hoje. Rampa pede uma forma
   nova em toda a colisão, só para esta fase. Fica como candidata a outro ciclo.
3. **Cair machuca?** Recomendo que não machuque o jogador, e que **tire um de vida do
   inimigo**: empurrar alguém da beirada vira uma jogada.
4. **Fase nova, em vez de mudar uma antiga.** As três de hoje servem de régua para saber se
   algo quebrou.

## O que ficou pronto (2026-12-28)

| critério | resultado |
|---|---|
| escada andando, sem a imagem tremer | sim, na cena 12 e na torre |
| cair da beirada, também empurrado | sim; o inimigo perde um de vida |
| inimigos sobem e descem sem ficar presos | nenhum preso em 200 partidas de robô na torre |
| tiros de um nível para o outro | sim, e a beirada protege |
| a espada não alcança o outro nível | sim, com teste automático |
| as três fases antigas jogam como antes | idênticas, bit a bit |

O casco não mudou, como se supunha. O que se aprendeu está na
[revisão da altura](decisions/0004-evoluir-por-jogo-alvo.md) e na
[terceira revisão de saúde](revisao-de-saude.md).
