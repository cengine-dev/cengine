# Roteiro do terreno

- **Escrito em:** 2026-12-30
- **Estado:** fechado em 2026-12-30 (cengine 0.38.0 a 0.41.2)
- **Regra que o governa:** [ADR 0004](decisions/0004-evoluir-por-jogo-alvo.md), com a Emenda 1
- **Vale para:** `cengine`, `diorama` e `arena`
- **Vem depois do:** [roteiro do chão que se move](roteiro-chao-que-se-move.md), fechado

## O jogo-alvo: a arena, com uma sétima fase num vale

**O vale:** um lugar aberto, de 40 por 40 m, com morros, uma baixada e pedras. Não há piso plano nem parede de tijolo no
meio: anda-se, luta-se e atira-se em cima do morro. A câmera segue o jogador, como na muralha.

**É o suficiente quando:**

- quem anda pelo morro sobe e desce sem tremer, sem sair do chão e sem enroscar entre um pedaço e outro;
- o corpo pisa **no que se vê**, e não um pouco acima nem um pouco dentro;
- encosta íngreme demais barra, e quem cai nela escorrega;
- a flecha e a bola de fogo param no morro, e quem está atrás dele não é visto;
- vinte inimigos perseguem por cima e em volta dos morros;
- o custo de andar **não cresce com o tamanho do terreno**;
- blocos, escadas e pontes funcionam em cima dele, e **as seis fases de hoje saem idênticas no robô, bit a bit.**

**Não terá:** caverna, túnel ou beiral no próprio terreno, terreno que muda durante o jogo, água, grama, mundo sem fim que
carrega aos pedaços, pés que se ajustam à ladeira (é o ciclo seguinte). Pedido fora desta lista vai para depois.

## O que é da engine e o que é do jogo

A engine responde sobre o terreno o que já responde sobre blocos: onde é o chão, onde o tiro bate, por onde se anda. O
formato do morro, o desenho e quem luta nele são do jogo.

**O casco não deve mudar.** O morro é uma malha como as outras, e ele já as desenha.

## De onde partimos (`cengine` 0.37.0, casco 0.47.1)

Hoje um morro só se faz com blocos girados, um por metro. Medido num rascunho fora do repositório, com um corpo de 1,8 m a
3 m/s:

| | blocos | um passo do `walk` | passos no ar | montar o caminho |
|---|---|---|---|---|
| morro de 20 x 20 m | 400 | 35 milésimos de ms | 10 de 321 | 3,6 s |
| morro de 40 x 40 m | 1.600 | 112 | 8 de 720 | não medi: levaria muito mais |
| para comparar, um chão plano de 40 x 40 m | 1 | | | 13 ms |

Entre um bloco e outro sobra degrau: a altura chegou a mudar 13 cm de um passo para o outro. Com vinte inimigos, só o andar
levaria 2,2 ms de um quadro de 16,7. Blocos não servem para isso.

## A forma: uma altura por ponto

O terreno é uma grade de pontos, cada um com a sua altura, ligados por triângulos. Para saber o que há embaixo de um
corpo, olham-se só as poucas casas em volta dele. Por isso o tamanho do lugar não pesa.

Ele entra ao lado das duas listas de hoje, as caixas retas e as giradas. Quem não tem terreno não paga nada.

## E a primeira pessoa?

O dono perguntou se isto serve também para um jogo em primeira pessoa. **Serve:** nada na `collision3d` nem na
`navigation3d` sabe onde está a câmera, e neste roteiro nada pode passar a saber. O que falta para a primeira pessoa fica
em volta delas, e não é deste ciclo:

| falta | onde |
|---|---|
| uma câmera no lugar do corpo, que gira por onde se olha. A de hoje, `Orbit`, gira em volta de um alvo | `cengine`, `camera3d` |
| o mouse preso à janela, dizendo quanto andou. Hoje ele diz só onde está | casco e `cengine`, `input` |
| a sombra perto e longe. Hoje ela cobre um círculo, e de cima basta | casco |
| não desenhar o que está fora da tela. De cima quase tudo está nela | casco |

## As etapas

| # | etapa | onde | fecha quando |
|---|---|---|---|
| 1 | O terreno e os tiros (**feita**, 0.38.0) | `cengine`, `diorama` | raio, tiro e contato batem no morro que se vê (cena 20, nova) |
| 2 | Andar nele (**feita**, 0.39.0) | `cengine`, `diorama` | anda, cai, escorrega e passa do morro para um bloco sem tranco (cena 20) |
| 3 | O caminho (**feita**, 0.40.0) | `cengine`, `diorama` | vinte perseguidores num morro, sem tranco (cena 17) |
| 4 | O terreno do arquivo (**feita**, 0.41.0) | `cengine`, `diorama` | um morro feito por script no Blender abre na cena, com a colisão igual ao desenho |
| 5 | O vale (**feita**, 0.41.1) | `arena` | a lista do jogo-alvo está cumprida |
| 6 | Revisão (**feita**, 0.41.2) | todos | experimental decidido, fichas de uso, revisão de saúde |

### 1. O terreno e os tiros

- As perguntas mais simples primeiro: raio, tiro com espessura e contato.
- A cena 20 abre com o morro na tela, bolas caindo nele e o ponto em que cada uma bate.

**Como se confere:** contra uma conta lenta que olha todos os triângulos. As duas têm de dar o mesmo, em morros sorteados.

### 2. Andar nele

**A etapa difícil.** A emenda entre dois triângulos é onde os jogos costumam errar: o corpo tropeça numa quina que não se
vê.

- Subir, descer, cair, escorregar na íngreme, passar do morro para uma ponte, uma escada e um elevador, e voltar.

**Como se confere:** um terreno plano tem de dar o mesmo que uma caixa, e um inclinado, o mesmo que a rampa de hoje. Num
morro sorteado, os pés nunca saem do chão nem entram nele.

### 3. O caminho

- O mapa pergunta ao `walk`, como hoje. O que muda é ele não precisar olhar tudo.
- Meta: abaixo de 150 ms para 40 x 40 m, ao abrir o jogo.

### 4. O terreno do arquivo

- O script do Blender faz o morro e escreve as duas coisas de uma vez: a malha que se vê e as alturas em que se pisa. Saindo
  do mesmo lugar, uma não discorda da outra. Você não precisa abrir o Blender.

### 5. O vale

- Primeiro as regras aceitam terreno, sem fase nova: o robô tem de sair idêntico.
- Depois a fase, com dificuldade acertada pelo robô e por você jogando.
- O pátio ganha a porta que leva direto a ela. A parede do fundo já tem cinco, e a sexta vai na parede da esquerda.

### 6. Revisão

A de sempre. A ficha da colisão ganha o terreno.

## O que pode dar errado

- **Tropeçar na emenda.** É o risco principal, e a etapa 2 existe para ele.
- **Mudar o que já funciona.** A régua é idêntico, e não parecido.
- **O morro tapar o jogador.** A câmera olha de cima, mas um morro alto na frente dela esconde quem está atrás. Os da fase
  ficam baixos do lado da câmera.
- **A sombra num lugar grande.** Ela cobre um pedaço em volta do jogador, como na muralha. Vê-se na etapa 5.
- **O caminho caro.** Se passar da meta, os pontos do mapa ficam mais espaçados no terreno aberto.
- **Pés que flutuam.** Na ladeira, um corpo reto fica com um pé no ar. É o ciclo seguinte, e este mostra quanto incomoda.

## Decidido pelo dono em 2026-12-30

1. **Uma altura por ponto, e não malha qualquer.** Assim é rápido em qualquer tamanho e simples de fazer, mas o terreno não
   tem caverna nem beiral. Se um lugar pedir um, faz-se com blocos por cima. Recomendo assim.
2. **A velocidade no morro.** Recomendo como na rampa: vista de cima, a mesma do plano, com 45 graus de limite. Subir mais
   devagar continua escolha de cada jogo.
3. **O morro nasce por script no Blender,** como a cripta, a ladeira e o fosso. A outra saída é você esculpir à mão e o
   script só exportar. Recomendo o script agora. O caminho de exportar fica pronto para os dois.
4. **Uma fase nova, a sétima e última,** maior que a tela, com um gigante no fim. Recomendo assim: as seis de hoje são a
   régua do ciclo.
