# Roteiro da luz e cor

- **Escrito em:** 2026-12-29
- **Estado:** aprovado em 2026-12-29, com as quatro recomendações do fim
- **Regra que o governa:** [ADR 0004](decisions/0004-evoluir-por-jogo-alvo.md), com a Emenda 1
- **Vale para:** `platform-theforge-common` (o casco), `diorama` e `arena`
- **Vem depois do:** [roteiro das camadas](roteiro-camadas.md), fechado

## O jogo-alvo: a arena em que o fogo brilha

Hoje a tela tem um teto: o que passa dele é cortado, canal por canal. O laranja de uma explosão perde
primeiro o vermelho, depois o verde, e vira amarelo ou branco chapado. O fogo ilumina o chão, mas ele
mesmo não brilha. E as quatro fases têm o mesmo sol: branco, vindo do mesmo lado.

**É o suficiente quando:**

- uma explosão clarear o chão e continuar laranja, sem mancha chapada;
- a bola de fogo, as tochas e as explosões tiverem um halo em volta;
- der para dizer que fase é só pela luz;
- a sombra não for uma cor só: o que olha para o céu e o que olha para o chão se distinguem;
- os textos e as barras de vida ficarem idênticos;
- os inimigos continuarem fáceis de ver nas quatro fases;
- o jogo continuar em 60 quadros por segundo, na placa de vídeo do dono;
- quem não ligar nada disso, como os jogos 2D, não mudar.

**Não terá:** reflexo de metal, bordas suavizadas, sombra de tocha, névoa, sol que se move, tela HDR,
exposição automática. Pedido fora desta lista vai para depois.

## O que é do casco e o que é do jogo

O casco responde: **como uma luz mais forte do que a tela aparece nela?** O jogo diz a cor e a força
de cada luz, e quanto halo quer.

**A `cengine` não deve mudar.** As regras da arena também não: o robô tem de sair idêntico.

## Uma ferramenta, e não um efeito da arena

A `cengine` e o casco existem para servir a vários jogos. Cada recurso deste ciclo segue quatro regras:

- **Os números são do jogo:** exposição, onde o halo começa, a força e o tamanho dele, as cores do céu e
  do chão. O casco não conhece fogo, tocha nem fase.
- **O padrão já serve.** Ligar é uma linha, e ajustar é opcional.
- **Desligado, não custa nada:** nem imagem na memória, nem trabalho na placa.
- **Poucos números.** Só entra o que dois jogos diferentes ajustariam de modo diferente.

A cena do `diorama` mostra o mesmo recurso em dois ambientes que não são os da arena: um dia claro e uma
noite com luzes frias. Se só ficar bom com fogo, a ferramenta está errada.

## De onde partimos (`cengine` 0.27.2, casco 0.44.1)

| | situação |
|---|---|
| a conta da luz | certa: as cores são somadas em escala linear e convertidas ao chegar à tela |
| o teto | a cena se desenha direto na imagem da tela, que guarda de 0 a 1. O resto se perde |
| o sol | aceita cor e direção. A arena só muda a força |
| a luz ambiente | uma cor só, igual de todos os lados |
| o fim da cena 3D | um ponto só no código, antes do primeiro texto. É onde a conversão entra |
| a placa do dono | a integrada do processador, numa janela de 1280 x 720. **Cada efeito na tela inteira pesa** |

**Quanto passa do teto,** no canal mais forte do chão, com 1 sendo o teto. É conta, e não medida; na
cripta, com um cinza médio no lugar da textura:

| | pátio | cripta | muralha | torre |
|---|---|---|---|---|
| bola de fogo a 1 m do chão | 1,2 | 0,9 | 1,5 | 0,9 |
| explosão a 1 m do chão, no primeiro instante | 3,2 | 2,9 | 4,1 | 2,5 |
| só o sol e a ambiente | 0,25 | 0,07 | 0,34 | 0,18 |

O dia a dia fica bem abaixo do teto. Só o fogo passa, e é ele que precisa mudar.

## As etapas

| # | etapa | onde | fecha quando |
|---|---|---|---|
| 1 | A luz forte não é cortada | casco e `diorama` | na cena nova, uma luz cresce até o ofuscante sem mudar de cor de repente |
| 2 | O que brilha tem halo | casco e `diorama` | na mesma cena, o fogo tem halo, e o chão ao sol não |
| 3 | A luz do céu e a do chão | casco e `diorama` | a sombra tem forma, e não uma cor só |
| 4 | A luz de cada fase | `arena` | a lista do jogo-alvo está cumprida |
| 5 | Revisão | todos | API experimental decidida, revisão de saúde repetida |

Cada etapa que mexe no casco é uma versão, e a seguinte só começa depois de conferida na tela.

### 1. A luz forte não é cortada

A cena 3D passa a se desenhar numa imagem à parte, que guarda valores acima de 1. Antes do primeiro
texto, ela vai para a tela por uma **curva**: até perto do teto nada muda; acima, a cor se comprime e
clareia aos poucos, em vez de ser cortada.

- **Quem quiser liga.** Desligado, o caminho é o de hoje.
- **A curva é uma conta pura,** com testes: nunca desce, nunca passa de 1, e não toca no que está abaixo.
- **O tempo da placa se mede desde aqui,** antes e depois. O registro atual não o separa: a espera pela
  tela o esconde.

### 2. O que brilha tem halo

O que passa do teto se espalha em volta, numa imagem menor, e soma ao resto.

- **Só o que passa do teto.** Chão claro ao sol não brilha.
- **Em tamanho reduzido,** que é o que o torna barato. Se a medida não couber, ele diminui antes de
  qualquer outra coisa.

### 3. A luz do céu e a do chão

A ambiente ganha duas cores: a que vem de cima e a que volta do chão. Uma face para cima e outra de
lado deixam de ter o mesmo tom na sombra. Com as duas iguais, a imagem é a de hoje.

### 4. A luz de cada fase

- **O sol ganha cor e direção por fase,** num lugar só, com a luz de cima e a de baixo.
- **O fogo se recalibra.** A força dele foi escolhida com o corte; sem ele, pode sobrar ou faltar.
- **Uma tecla compara com o de antes,** só para conferir. Sai na revisão.

### 5. Revisão

A de sempre, e uma **ficha de uso** de cada ferramenta do ciclo: para que serve, como ligar, o que cada
número muda, quanto custa e quando não usar. Uma pergunta a mais: **o que passou a sobrar?** O clarão da explosão foi feito para
parecer brilho, e talvez não precise mais ser tão forte.

## O que pode dar errado

- **Pesar demais.** É o maior risco do ciclo. A placa é modesta, e desenhar a tela inteira mais vezes
  custa sempre, com ou sem inimigos. Por isso se mede na etapa 1, e não no fim.
- **Ninguém perceber.** Já aconteceu no som. Por isso há teclas para ligar e desligar, no `diorama` e na
  arena, e a calibragem é na tela do dono.
- **O contrário: brilho demais.** Halo em tudo cansa e esconde o golpe que vem.
- **O texto mudar de cor.** Ele se desenha depois da conversão, e não pode passar por ela.
- **As fases saírem do tom.** As cores de hoje foram aprovadas uma a uma. A curva não toca nelas; quem
  muda é a etapa 4, uma fase de cada vez.
- **Eu não vejo a tela.** Confiro contas e registros. Se ficou bonito, só o dono diz.

## Decidido pelo dono em 2026-12-29

1. **As cores comuns ficam como estão,** e só a luz forte muda. Recomendo: a outra opção é uma curva de
   cinema, que muda o contraste de tudo e pediria refazer as quatro fases.
2. **Halo discreto, só no fogo e nas explosões.** Recomendo: o halo mostra o que é perigoso, e em tudo
   ele perderia esse sentido.
3. **Cada fase com o seu sol:** pátio de fim de tarde dourado, muralha de pôr do sol, torre de luar
   azul, e a cripta quase só com as tochas. Recomendo.
4. **Reflexo de metal e bordas suavizadas ficam para depois.** Recomendo: os dois também pesam na placa.
   Com o custo deste ciclo medido, dá para saber se cabem.
