# Roteiro da navegação

- **Escrito em:** 2026-12-29
- **Estado:** aprovado pelo dono em 2026-12-29, com as quatro recomendações
- **Regra que o governa:** [ADR 0004](decisions/0004-evoluir-por-jogo-alvo.md), com a Emenda 1
- **Vale para:** `cengine`, `diorama` e `arena`
- **Vem depois do:** [roteiro da luz e cor](roteiro-luz.md), fechado

## O jogo-alvo: a arena em que ninguém precisa explicar o mapa aos inimigos

Os inimigos já contornam obstáculos e sobem escada. Só que quem faz isso é um código da arena, e ele
precisa que cada fase **declare** o que é patamar e o que é escada. Um jogo novo teria de escrever tudo de
novo, e um mapa desenhado no Blender não diz onde estão as escadas.

**É o suficiente quando:**

- o mapa de por onde se anda sair só das caixas da colisão, sem declarar patamar nem escada;
- um corpo chegar de qualquer lugar a qualquer outro aonde se possa ir andando, sem ficar preso;
- o caminho for o de uma pessoa: reto quando dá, e dobrando rente às quinas, sem zigue-zague;
- corpos de tamanhos diferentes tiverem caminhos diferentes: o gigante não tenta passar onde não cabe;
- quando não der para chegar, a resposta disser isso e levar ao ponto mais perto;
- nenhum inimigo andar no lugar, em mil partidas do robô por fase;
- a arena usar a ferramenta nas quatro fases, e o código de caminho dela encolher;
- o jogo continuar em 60 quadros por segundo.

**Não terá:** porta que abre, obstáculo que se move, pulo, inimigos que combinam um cerco, desvio entre
corpos que se cruzam, terreno irregular. Pedido fora desta lista vai para depois.

## O que é da engine e o que é do jogo

A engine responde: **por onde este corpo vai daqui até ali?** Quem persegue quem, quando parar, quando
recuar e quem espera na beirada são da arena.

**O casco não deve mudar.**

### O veto antigo

Achar caminho na engine foi vetado na revisão do Tactics, e o
[roteiro da altura](roteiro-altura.md) manteve o veto. O motivo: os dois jogos com inimigos que andam, o
zelda e o delve, tinham **escolhido** perseguir em linha reta. **O dono retirou o veto em 2026-12-29.** O que mudou
desde então:

- a arena escolheu o contrário, e usa caminho nas quatro fases;
- o defeito descrito abaixo nasceu de a arena refazer, de modo aproximado, uma conta que a `collision3d`
  já faz exata;
- a `cengine` passou a ter o que faltava para isto ser geral: corpo, degrau e chão (`walk`).

O zelda e o delve continuam certos para eles. A ferramenta é opcional, como as outras.

## De onde partimos (`cengine` 0.27.2, casco 0.47.1)

`arena/src/arena/domain/Caminho.cpp`, cerca de 230 linhas: as quinas de cada obstáculo, um passo para
fora, e quais enxergam quais.

| | situação |
|---|---|
| custo de uma pergunta | 2 µs no pátio, 3,7 na torre: é a régua do que vier |
| montar o mapa | de 18 a 33 µs, com 5 a 10 obstáculos |
| com muitos obstáculos | cresce com o **cubo** do número de quinas. Serve à arena, e não a um mapa grande |
| escadas e patamares | declarados à mão em cada fase |
| dois tamanhos de corpo | um mapa para cada, e a arena já faz assim com o gigante |

### O inimigo que anda no lugar: causa achada

Aberto desde a revisão da altura, em cerca de 1 de cada 200 partidas do robô. Uma sonda mediu mil
partidas por fase: 41 tiveram alguém preso, com 99 casos. **Todos são o mesmo:** o jogador rente à quina de
um obstáculo, e o inimigo encostado nele, a 0,8 m.

O código engorda cada caixa pelo raio do corpo e a deixa com **canto quadrado**. O corpo é redondo, e por
isso cabe num pedacinho que o mapa diz ser parede. Quem está ali não é visto por ninguém: nem acham
caminho até ele, nem o golpeiam. O golpe do jogador passa pela mesma conta, e dali também não acerta.

Trocada a conta pelo `sweep` da `collision3d`, que é redondo, num rascunho fora do repositório:

| fase | presos, antes | presos, depois | vitórias do robô, antes | depois |
|---|---|---|---|---|
| pátio | 7 | 0 | 94,8% | 93,9% |
| cripta | 20 | 0 | 65,7% | **56,2%** |
| muralha | 14 | 0 | 49,2% | 49,1% |
| torre | 0 | 0 | 50,4% | 49,3% |

**A cripta fica mais difícil para o robô:** a conta também decide quem o arqueiro enxerga, e as colunas dela
passam a esconder um pouco menos. O robô não joga como uma pessoa; quem decide é a partida do dono.

## As etapas

| # | etapa | onde | fecha quando |
|---|---|---|---|
| 1 | O canto redondo (**feita**) | `arena` | ninguém anda no lugar, e o dono jogou a cripta |
| 2 | O mapa de por onde se anda (**feita**, 0.28.0) | `cengine`, `diorama` | a cena pinta no chão onde cada corpo cabe, com as escadas achadas sozinhas |
| 3 | O caminho | `cengine`, `diorama` | bonecos seguem um alvo por um labirinto de dois andares |
| 4 | A arena usa | `arena` | as quatro fases sem declarar nada ao caminho |
| 5 | Revisão | todos | experimental decidido, ficha de uso, revisão de saúde |

Cada etapa que mexe na engine é uma versão, e a seguinte só começa depois de conferida na tela.

### 1. O canto redondo

Pequena, e antes de tudo: é um defeito do jogo de hoje, e com ele corrigido a etapa 4 tem uma régua limpa. Um teste
põe o jogador na quina, e o inimigo tem de golpeá-lo.

### 2. O mapa

Módulo novo, `navigation3d`, sobre a `collision3d`. Entram as caixas, o corpo (raio, altura, degrau) e o
tamanho da célula. O chão é coberto por uma grade, e cada célula guarda **em que alturas** o corpo cabe em pé.
Vizinhas se ligam quando a diferença é de até um degrau: a escada aparece sozinha, e a beirada não liga.

- Uma célula pode ter mais de um andar: passar por baixo de uma ponte funciona.
- As respostas de "cabe aqui?" vêm da `collision3d`. Nenhuma conta de colisão é refeita: foi o que criou o
  defeito acima.
- O mapa não muda depois de pronto. Se o cenário mudar, monta-se outro.

**A cena do `diorama` não é a arena:** é um labirinto de dois andares, com uma ponte, e uma tecla que troca o
tamanho do corpo.

### 3. O caminho

- Dado um mapa, uma origem e um destino, devolve os pontos do caminho, ou só o próximo a perseguir.
- A busca anda pela grade, e o resultado é **esticado** como um fio, para não sair em zigue-zague.
- Sem chegada possível, devolve o caminho até o ponto mais perto, e avisa.
- A mesma pergunta dá sempre a mesma resposta: o robô depende disso.

**Como se confere:** mapas sorteados, com o corpo andando de verdade pelo `walk`, de todo lugar para todo
lugar. Se a busca diz que há caminho, ele tem de chegar.

**O custo a medir:** uma busca em grade será mais cara do que os 2 µs de hoje. O teto é **0,5 ms por quadro**
com 20 inimigos num mapa de 40 x 40 m. Se passar, os inimigos que perseguem o mesmo alvo dividem uma busca só.

### 4. A arena usa

O `Caminho` passa a ser uma camada fina, ou some. Ficam na arena as perguntas que são regra dela, como a
beirada onde o arqueiro espera. Os degraus continuam declarados para o **desenho**, e o caminho deixa de olhar
para isso.

O robô **não** sairá idêntico, porque os caminhos mudam um pouco. A régua: ninguém preso, e vitórias a até 3
pontos das da etapa 1, em mil partidas por fase. Fora disso, explica-se antes de seguir.

### 5. Revisão

A de sempre, mais a **ficha de uso** em `docs/`, a primeira da `cengine`.

## O que pode dar errado

- **Passagem estreita que a grade não vê.** Com célula grande, um vão onde o corpo cabe justo some. O tamanho
  da célula é do jogo, e a ficha dirá como escolher.
- **Duas respostas diferentes:** o mapa diz que cabe, e o `walk` não passa. É o defeito de hoje com outra roupa,
  e é o que os mapas sorteados procuram.
- **Inimigos em fila.** Com o mesmo caminho para todos, eles andam em fila. Hoje já é assim, e o empurrão
  entre corpos os espalha. Cerco combinado é outro ciclo.
- **Mudança que não se vê.** A etapa 4 troca o que está por baixo: o que se percebe jogando é a etapa 1, e o
  resto aparece no `diorama`.

## Decidido pelo dono em 2026-12-29

1. **Retirar o veto** e pôr a navegação na `cengine`. Recomendo retirar, pelos três motivos acima.
2. **Grade, e não quinas.** As quinas são mais baratas e exatas, mas precisam que alguém declare os andares, e
   ficam caras em mapa grande. Recomendo a grade: só pede as caixas.
3. **Corrigir a quina já, na etapa 1**, mesmo que a cripta fique mais difícil. Recomendo corrigir e você jogar.
   Se pesar, o ajuste é nos números dos arqueiros, e não no defeito.
4. **Nenhuma fase nova nem mudada neste ciclo.** Recomendo assim: as quatro servem de régua. Um mapa mais
   complicado fica para quando a ferramenta estiver provada.
