# Roteiro da primeira pessoa

- **Escrito em:** 2026-12-30
- **Estado:** fechado em 2026-12-31 (cengine 0.42.0 a 0.43.1, casco 0.48.0 a 0.52.1)
- **Regra que o governa:** [ADR 0004](decisions/0004-evoluir-por-jogo-alvo.md), com a Emenda 1
- **Vale para:** `cengine`, casco, `diorama` e `arena`
- **Vem depois do:** [roteiro do terreno](roteiro-terreno.md), fechado

## O jogo-alvo: a arena, vista pelos olhos do guerreiro

Uma tecla troca a câmera de cima pela dos olhos, e de volta, em qualquer uma das sete fases. As regras, os inimigos e a
dificuldade são os mesmos.

**É o suficiente quando:**

- mexer o mouse girar a vista na hora, sem atraso, tranco nem limite ao chegar na borda da tela;
- andar para trás e para os lados não mudar para onde se olha;
- o golpe e a bola de fogo saírem para onde se olha;
- subir escada, ladeira e morro não tremer a vista;
- a sombra for nítida ao pé do jogador e existir até o fundo do vale;
- a placa levar menos de 6 ms por quadro, dos 16,7, em todas as fases;
- sair da janela, ou apertar ESC, soltar o mouse sempre;
- **quem joga de cima não notar diferença, e as sete fases saírem idênticas no robô, bit a bit.**

**E, fora da câmera:** quando a placa travar, o registro disser o que ela estava fazendo.

**Não terá:** pulo, corrida, agachar, mira que aproxima, corpo inteiro do jogador na tela, balanço da câmera ao andar,
controle, tela de opções. Pedido fora desta lista vai para depois.

## O que é da engine, do casco e do jogo

- **`cengine`:** a conta da câmera nos olhos, quanto o mouse andou, e o que está ou não à vista. Nada disso precisa de
  janela, e tudo se testa sem ela.
- **Casco:** prender o mouse à janela, as duas sombras, não desenhar o que não se vê, e o registro da trava.
- **Jogo:** a que altura ficam os olhos, a velocidade do mouse, as teclas, e o que aparece na mão.

## De onde partimos (`cengine` 0.41.2, casco 0.47.1)

| | hoje | falta |
|---|---|---|
| câmera | `Orbit`, que gira em volta de um alvo | uma que fica num ponto e olha para um lado |
| mouse | diz **onde** está, e para na borda da tela | dizer **quanto andou**, com o ponteiro preso e escondido |
| teclado | só as setas e o espaço contam como tecla segurada | as letras. Sem isso não há WASD |
| sombra | um mapa de 2048 pontos cobre um círculo só. Maior, a borda engrossa | um círculo perto, nítido, e outro longe |
| desenho | tudo é enviado, esteja à vista ou não | deixar de fora o que está atrás |
| regras da `arena` | o guerreiro olha para onde anda | poder olhar para um lado e andar para outro |
| trava da placa | o registro diz só que ela parou | dizer em que desenho |

A colisão, o terreno e a navegação não mudam: nenhuma sabe onde está a câmera.

## As etapas

| # | etapa | onde | fecha quando |
|---|---|---|---|
| 1 | O registro da trava (**feita**, casco 0.48.0) | casco, `diorama`, `arena` | uma queda simulada deixa no registro o último desenho feito |
| 2 | Olhar em volta (**feita**, cengine 0.42.0 e casco 0.49.0) | `cengine`, casco, `diorama` | anda-se pelo morro com WASD e mouse (cena 21, nova) |
| 3 | A sombra perto e longe (**feita**, casco 0.50.0) | casco, `diorama` | nítida ao pé e presente a 40 m (cena 21) |
| 4 | Só o que se vê (**feita**, cengine 0.43.0 e casco 0.51.0) | `cengine`, casco, `diorama` | a mesma imagem com menos desenhos (cena 21) |
| 5 | Os olhos do guerreiro (**feita**, arena, task 24) | `arena` | a lista do jogo-alvo está cumprida |
| 6 | Revisão (**feita**, cengine 0.43.1 e casco 0.52.1) | todos | experimental decidido, fichas de uso, revisão de saúde |

### 1. O registro da trava

A placa anota cada desenho que começa e que termina, numa memória que sobrevive à queda dela. O recurso do Windows para
isto, o DRED, foi testado e só entrega o histórico numa trava de verdade: não haveria como conferi-lo antes. Dele fica o
aviso de memória já solta.

O que ele responde, e o que se conclui:

| o registro diz | aponta para |
|---|---|
| a placa leu memória que já foi solta | defeito nosso, com o nome do recurso |
| parou sempre no mesmo tipo de desenho | suspeita nossa, e já se sabe onde procurar |
| parou cada vez num lugar | a máquina |

- Junto vão a fase, há quantos segundos ela carregou, e o que se carregou ou soltou por último. As duas travas de
  2026-12-30 vieram 10 e 12 segundos depois de uma fase carregar.
- Mede-se quanto custa. A placa anotar cada comando não é de graça.

**Como se confere:** o Windows deixa um programa derrubar a própria conexão com a placa. Uma tecla da bancada faz isso, e o
registro tem de sair. **Não vou provocar uma trava de verdade.** Por isso a etapa fecha com a queda simulada, e a prova real
fica para a próxima vez em que acontecer.

### 2. Olhar em volta

- A câmera dos olhos, na `camera3d`: posição, giro e inclinação, com limite para não virar de ponta-cabeça.
- O mouse preso, lido direto do aparelho: assim ele não para na borda, e a aceleração do Windows não atrapalha a mira.
- **Soltar o mouse é a parte séria:** ESC, trocar de janela, minimizar e a mensagem da trava. Um ponteiro preso num jogo
  travado obriga a reiniciar o computador.
- As letras passam a contar como seguradas.
- A cena 21 abre já nos olhos, no morro que a cena 20 usa.

**Como se confere:** a câmera dos olhos e a `Orbit`, postas no mesmo lugar, têm de dar a mesma imagem.

### 3. A sombra perto e longe

- Dois círculos em vez de um, cada um com o seu mapa. O desenho escolhe o de perto quando pode, e mistura na passagem.
- Quem pede um só continua com um só, sem pagar nada.

**Custo:** o que faz sombra é desenhado duas vezes. A etapa 4 devolve parte disso.

### 4. Só o que se vê

- Cada malha ganha uma esfera que a envolve, calculada ao carregar. Se a esfera está toda fora da vista, ela não vai para a
  placa.
- **O que está atrás de quem olha ainda pode fazer sombra à frente.** A conta da sombra é outra: a partir da luz.

**Como se confere:** com e sem o descarte, a imagem tem de ser a mesma. E, em posições sorteadas, nada que aparece na tela
pode ter sido deixado de fora.

### 5. Os olhos do guerreiro

- Primeiro as regras aceitam olhar para um lado e andar para outro, sem câmera nova: o robô tem de sair idêntico.
- Depois a câmera, a espada na mão, o golpe e o fogo, e o som que gira com a cabeça.
- O portão, as tochas e os textos precisam ser vistos de frente, e não só de cima.

### 6. Revisão

A de sempre. A câmera e o mouse ganham ficha de uso.

## O que pode dar errado

- **Enjoo.** Vista que treme, ou que atrasa, cansa em minutos. A escada já tem o `stepLag`, feito para isto. É você jogando
  que decide.
- **Os cenários foram feitos para serem vistos de cima.** Na cripta e no vale as paredes têm 1,5 m, e os olhos ficam acima
  delas: por cima do muro vê-se a cor de fundo. Não é defeito, mas vai parecer cenário de teatro. Céu e paredes altas são
  outro ciclo.
- **A parede da frente é de vidro,** para a câmera de cima ver a luta. Nos olhos, tem de ser igual às outras.
- **A placa.** É a integrada do processador. Mais sombra e mais coisa ao longe custam, e por isso a meta de 6 ms está na
  lista.
- **A dificuldade muda, mesmo com as regras iguais:** de dentro não se vê quem vem por trás. O robô não mede isto.
- **O registro não achar culpado.** Se a próxima trava não disser nada, ainda se terá descartado memória solta.

## Decidido pelo dono em 2026-12-30

1. **Uma troca de câmera na `arena`,** nas sete fases de hoje, e não um jogo novo nem uma fase feita para isto. Recomendo
   assim: prova-se que a engine serve às duas vistas com o mesmo jogo, e o ciclo fica curto.
2. **As teclas:** WASD anda, o mouse olha, o botão esquerdo golpeia e o direito lança o fogo. De cima, tudo continua como
   hoje. Recomendo assim, com a tecla `C` para trocar de vista.
3. **Na mão aparece só a espada,** sem braços nem corpo. O boneco foi feito para ser visto de longe, e de perto mostraria
   por dentro. Recomendo a espada agora, e os braços se um jogo pedir.
4. **O registro da trava fica sempre ligado na `arena`,** se custar menos de 3% do quadro. A trava é rara, e um registro que
   se liga depois dela não serve. Se custar mais, fica desligado e uma linha de configuração o liga.
