# Roteiro do cenário

- **Escrito em:** 2026-12-28
- **Estado:** fechado em 2026-12-29
- **Regra que o governa:** [ADR 0004](decisions/0004-evoluir-por-jogo-alvo.md), com a Emenda 1
- **Vale para:** `cengine`, `platform-theforge-common` (o casco), `diorama` e `arena`
- **Vem depois do:** [roteiro da altura](roteiro-altura.md), fechado

## O jogo-alvo: a cripta, com cenário de verdade

Hoje as quatro fases são caixas de cor lisa, escritas em C++. Neste ciclo a cripta passa a
vir do Blender: pedras, colunas, túmulo e tochas com forma, textura e relevo. Quem desenha
é um **script**, como nos modelos dos bonecos.

**É o suficiente quando:**

- a cripta inteira vier de arquivo: o que se vê, onde se bate, as luzes, os portões e a
  saída;
- mudar uma parede for rodar o script e abrir o jogo, **sem recompilar**;
- o que se vê e onde se bate não discordarem: ninguém para no ar nem entra na pedra;
- as regras jogarem igual: o robô, bit a bit, nas quatro fases;
- um arquivo errado disser o que está errado e em que linha, em vez de abrir uma fase torta.

**Não terá:** editor dentro do jogo, recarregar com o jogo aberto, caixa girada, colisão com
a malha, objetos que quebram, sombra das tochas, nível de detalhe. Pedido fora desta lista
vai para depois.

## O que é da engine e o que é do jogo

A engine responde: **o que há neste arquivo?** Objetos para desenhar, caixas, luzes e
pontos, cada um com um nome. Ela não sabe o que é um portão nem uma tocha.

O jogo dá sentido aos nomes. E **quem entra, em que ordem e quantos de cada vez continua em
C++**: isso é regra, e o Blender não é lugar para ela.

## De onde partimos (`cengine` 0.25.0, casco 0.38.0)

| | situação |
|---|---|
| do Blender ao jogo | uma ferramenta do `diorama` converte malha, textura e animação. **Só isso:** posição, caixas e luzes se perdem |
| textura e relevo | o casco já desenha os dois; na arena, só cor, e só nos bonecos |
| material | um por desenho: um objeto de pedra e madeira são dois |
| luzes | até 8 ao mesmo tempo, e as que mais aparecem ganham. A cripta usa 4 tochas, mais o fogo e o portão |
| relevo sem o dado que ele exige | sai errado **e parece certo** ([task 22 do casco](../../platform-theforge-common/.ai/task/22-a-tangente-que-nao-veio.md), aberta) |
| o que está fora da tela | é desenhado do mesmo jeito: nada o descarta |
| ler arquivo de texto | a `cengine` não lê nenhum |

## As etapas

| # | etapa | onde | fecha quando |
|---|---|---|---|
| 1 | O arquivo de cena (**feita**, 0.26.0) | `cengine` | lê objetos, caixas, luzes e pontos, e recusa o que estiver errado |
| 2 | Do Blender ao arquivo (**feita**) | ferramenta e `diorama` | uma cena de teste aparece igual ao Blender, com as caixas por cima (cena nova) |
| 3 | A cripta vem do arquivo (**feita**) | `arena` e casco (0.39.0) | a cripta de hoje, ainda de cubos, igual para o olho e para o robô |
| 4 | A cripta vestida (**feita**) | `arena` | pedra, relevo e tochas no lugar dos cubos |
| 5 | Revisão (**feita**) | todos | API experimental decidida, revisão de saúde repetida |

Cada etapa que mexe na engine é uma versão, e a seguinte só começa depois de conferida na
tela, quando houver o que ver.

### 1. O arquivo de cena

Um módulo novo, sem nada gráfico: entra texto, sai uma lista. Um item por linha, assim:

    scene 1
    material pedra colorMap=cripta/pedra.tex normalMap=cripta/pedra_relevo.tex
    object coluna mesh=coluna.bin material=pedra at=-3,0,-4
    box    coluna min=-3.5,0,-4.5 max=-2.5,1.5,-3.5
    light  tocha  at=-3,1.85,-4 color=1,0.55,0.15 intensity=14 range=5
    point  portao at=-6,0,-7

- **Texto, e não binário:** dá para ler, comparar no git e corrigir à mão.
- **Formato próprio, e não JSON:** nada aqui lê JSON, e trazer uma biblioteca para quatro
  tipos de linha custa mais que o leitor.
- Nome desconhecido, número inválido ou campo faltando: erro, com a linha.
- A ordem do arquivo é a ordem da lista. A etapa 3 depende disso.

### 2. Do Blender ao arquivo

A ferramenta do `diorama` ganha a exportação da cena. Um objeto repetido, como a coluna, é
**uma malha e várias posições**. As caixas de colisão são objetos com nome próprio, e uma
caixa girada é **recusada na exportação**: girá-la calada poria a colisão no lugar errado.

A task 22 se resolve aqui: a ferramenta recusa material com relevo em malha que não traga a
tangente. É o ponto em que se sabe dos dois.

A cena nova mostra o resultado, com uma tecla para ver as caixas por cima. As doze teclas do
`diorama` acabaram: ela precisa de outra forma de chegar até lá.

### 3. A cripta vem do arquivo

Só trocar de onde vem. O script gera a cripta de hoje, e a `Fase` sai do arquivo.

- O arquivo de cena **entra no git**, ao contrário das malhas: os testes e o robô precisam
  dele, e rodam sem o Blender.
- Um teste compara a cripta lida com a que está hoje em C++, antes de esta sair.
- Arquivo faltando ou errado: o jogo diz qual e fecha. Não há fase reserva escondida.

### 4. A cripta vestida

Blocos de pedra na parede, lajes, colunas, túmulo e suportes de tocha. As texturas saem do
próprio script: nada baixado, nenhuma licença para conferir.

- **A caixa manda.** O visual cabe nela, com sobra de poucos centímetros. Um teste confere
  caixa contra malha.
- **A parede da frente** continua de vidro, para não tapar.
- **Medir:** quanto o quadro passou a custar, no `Release`. Só se pesar entra o descarte do
  que está fora da tela.

### 5. Revisão

A de sempre. Uma pergunta a mais: **as outras três fases valem a mudança?** A resposta sai do
que a cripta custou, e não de querer todas iguais.

## O que pode dar errado

- **Virar um editor.** O arquivo descreve um lugar parado. Se pedir porta que abre ou
  gatilho, é outra conversa.
- **O bonito por script.** Gerar pedra por código dá um resultado simples e regular. Se não
  convencer na tela, o caminho existe: desenhar por cima no Blender, com o mesmo exportador.
  Mas o script sobrescreve o desenho, então um dos dois passa a ser a fonte.
- **Ver mal quem luta.** Relevo e textura demais escondem flecha e inimigo. O chão fica
  calmo, e a etapa 4 só fecha jogando.
- **A placa de vídeo desta máquina**, que trava sozinha. Uma cena mais pesada pode fazer isso
  aparecer mais. Reinstalar o driver com limpeza antes da etapa 2.

## Decidido pelo dono em 2026-12-28

1. **Só a cripta neste ciclo.** Recomendo: ela é pequena e fechada, já tem tochas, e as
   outras três ficam de régua.
2. **Quem entra e quando continua em C++.** Recomendo: é regra, e tem testes.
3. **Texturas feitas pelo script.** Recomendo, em vez de baixar: nada a licenciar, e
   qualquer um gera de novo.
4. **O leitor mora na `cengine`,** como módulo novo. Recomendo: não tem nada gráfico, e a
   arena precisa dele nos testes, que rodam sem o casco.

## O que ficou pronto (2026-12-29)

| critério | resultado |
|---|---|
| a cripta inteira vem de arquivo | sim: o que se vê, as caixas, as luzes, os portões e a saída |
| mudar uma parede sem recompilar | sim: rodar o `gerar_cripta.py` e abrir o jogo |
| o que se vê e onde se bate concordam | o próprio script confere, e não grava se discordarem |
| as regras jogam igual | idênticas, bit a bit, nas quatro fases |
| arquivo errado diz o que está errado | sim, com a linha, e o jogo fecha |

**As outras três fases valem a mudança?** Para a engine, não: usariam o que a cripta já usa,
sem pedir nada novo. Para o jogo, é gosto. O preço de cada uma é um script como o da cripta,
de umas 200 linhas, e jogar de novo. Fica para o dono decidir, fora do ADR 0004.

O que se aprendeu está na [revisão do cenário](decisions/0004-evoluir-por-jogo-alvo.md) e na
[quarta revisão de saúde](revisao-de-saude.md).
