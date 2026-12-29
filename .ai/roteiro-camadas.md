# Roteiro da animação em camadas

- **Escrito em:** 2026-12-29
- **Estado:** aprovado em 2026-12-29, com as quatro recomendações do fim
- **Regra que o governa:** [ADR 0004](decisions/0004-evoluir-por-jogo-alvo.md), com a Emenda 1
- **Vale para:** `platform-theforge-common` (o casco), `diorama` e `arena`
- **Vem depois do:** [roteiro do som](roteiro-som.md), fechado

## O jogo-alvo: a arena em que se luta andando

Hoje o guerreiro para para golpear: 0,54 s na espada e 0,58 s no fogo, plantado no chão. O corpo
toca uma animação de cada vez, e as regras seguem isso. Neste ciclo as pernas andam enquanto os
braços golpeiam ou lançam.

**É o suficiente quando:**

- o guerreiro golpear e lançar fogo andando, sem os pés pararem nem os braços perderem o golpe;
- golpear para um lado andando para outro parecer natural, inclusive de costas;
- parado, o golpe for o de hoje, com o corpo inteiro;
- a espada ferir no instante em que chega, e o fogo sair da mão, andando ou não;
- começar e parar de andar no meio do golpe não der tranco;
- os inimigos, que não mudam, jogarem igual;
- a dificuldade continuar perto da de hoje, medida pelo robô e jogada pelo dono.

**Não terá:** animação nova de levar golpe, pés que se ajustam ao degrau, corpo mole ao cair,
animação que move o personagem, combo, esquiva. Pedido fora desta lista vai para depois.

## O que é do casco e o que é do jogo

O casco responde: **que parte do corpo toca qual animação, e com quanto peso?** O jogo diz que
ossos são de cima, quando cada parte muda e para onde o corpo aponta. Nas regras da arena, andar
deixa de ser o contrário de golpear.

**A `cengine` não deve mudar**, a não ser por uma tecla nova para a cena do `diorama`.

## De onde partimos (`cengine` 0.27.2, casco 0.42.1)

| | situação |
|---|---|
| a transição de hoje | um peso por animação, para o corpo inteiro (`TransicaoDeClipes`) |
| o The-Forge | já mistura com um peso por junta. Ninguém aqui usou ainda |
| o ritmo | o `update` acelera **todas** as animações do ator: a arena usa isso para casar o passo com a velocidade. Andando e golpeando, a espada chegaria antes da hora do dano |
| o esqueleto da arena | sete ossos; tronco, cabeça e braços saem do mesmo galho, e as pernas, do quadril |
| as animações | as de golpe também mexem as pernas: um passo à frente. Servem como estão |
| as regras | `Acao` é uma coisa só: ou anda, ou golpeia |
| a direção | um giro só para o corpo. O golpe se vira para o alvo, que pode estar atrás de quem anda |
| o `diorama` | nenhum boneco tem animação de andar |

## As etapas

| # | etapa | onde | fecha quando |
|---|---|---|---|
| 1 | Duas partes, dois movimentos | casco e `diorama` | na cena nova, um boneco anda e golpeia ao mesmo tempo |
| 2 | O tronco se vira | casco e `diorama` | na mesma cena, ele anda para um lado e golpeia para outro |
| 3 | Golpear andando, nas regras | `arena` | testes e robô; com a velocidade do golpe em zero, tudo idêntico |
| 4 | O guerreiro luta andando | `arena` | a lista do jogo-alvo está cumprida |
| 5 | Revisão | todos | API experimental decidida, revisão de saúde repetida |

Cada etapa que mexe no casco é uma versão, e a seguinte só começa depois de conferida na tela.

### 1. Duas partes, dois movimentos

Um ator ganha uma segunda camada: um osso, e tudo o que sai dele, segue outra animação.

- **A conta dos pesos fica sem The-Forge**, como a `TransicaoDeClipes`, e testada sem janela: em
  cada osso, a soma é sempre um, em qualquer ponto da transição.
- **Quanto a camada toma das pernas é um número**, e não um sim ou não. Parado, o golpe usa o
  corpo inteiro, como hoje; ao começar a andar, as pernas passam para o passo aos poucos.
- **Cada animação tem o seu ritmo.** O passo acelera, e o golpe não.
- **Quem não usa camada não muda.** Os projetos antigos compilam o casco.

A cena nova precisa de um boneco com pernas, gerado por script, e de uma tecla: as catorze de
hoje estão tomadas. Nela se liga e desliga a camada, para comparar.

### 2. O tronco se vira

As pernas apontam para onde o corpo anda, e o tronco, para o alvo.

- **Até um limite, o tronco torce.** Além dele, as pernas andam **para trás**: a mesma animação,
  tocada ao contrário.
- **Sem vaivém no limite:** andando perto dele, as pernas não podem trocar de lado a cada passo.
- **A mão continua no lugar.** A torção é em volta do eixo do corpo, e o ponto de onde sai o fogo
  não pode mudar. Há um teste para isso.

A conta de quanto torcer e quando inverter é pura, com testes. O casco só aplica.

### 3. Golpear andando, nas regras

Testado sem tela. Andar passa a ser algo que se faz **junto** com o golpe, e não em vez dele.

- **Uma velocidade própria durante o golpe**, num número só.
- **O golpe não gira depois de começar.** Só os pés obedecem às setas.
- **Levar um golpe continua interrompendo tudo.**

**Como se confere:** com essa velocidade em zero, o robô tem de sair idêntico, bit a bit, nas
quatro fases. Só então ela sobe, e as vitórias se comparam. O robô precisa aprender a andar
golpeando, senão a medida não diz nada.

### 4. O guerreiro luta andando

O desenho junta as três anteriores. É a etapa que se julga jogando: se o golpe pesa, se os pés
deslizam, se ficou fácil demais.

### 5. Revisão

A de sempre. Uma pergunta a mais: **os inimigos ganhariam com isto?** Um bruto que golpeia andando
é outro inimigo, e a arena só deve pedir isso depois de o guerreiro ficar bom.

## O que pode dar errado

- **Pés deslizando.** O passo foi feito para uma velocidade. Golpeando mais devagar, o ritmo tem
  de cair junto.
- **O jogo ficar fácil.** Hoje parar é o preço do golpe. É o maior risco do ciclo, e por isso há
  uma velocidade menor, o robô e o dono.
- **A espada errar o tempo.** O dano sai num instante fixo das regras: a animação do golpe não
  pode acelerar nem recomeçar porque os pés mudaram.
- **O tronco torcido parecer quebrado.** São caixas presas a ossos, sem pele que estique. O limite
  se escolhe na cena, olhando.
- **Dois modos de fazer a mesma coisa.** Depois da etapa 1, a transição do corpo inteiro tem de
  ser o caso simples da mesma conta, e não uma segunda conta ao lado.

## Decidido pelo dono em 2026-12-29

1. **Só o guerreiro golpeia andando.** Os inimigos ficam como estão. Recomendo: "ele não se vira
   depois de começar, e sair da frente é a defesa" é a regra que faz a luta funcionar.
2. **Andar mais devagar durante o golpe,** a uns 60% da velocidade. Recomendo: dá para reposicionar,
   e fugir golpeando continua custando algo. O número final sai jogando.
3. **Parado, o golpe fica como é hoje,** com o passo à frente. Recomendo: já está bom, e serve de
   régua.
4. **Nenhuma animação nova,** nem a de levar golpe. Recomendo: a novidade é a mistura. Reagir a um
   golpe fica fácil depois dela, e pode ser o ciclo seguinte.
