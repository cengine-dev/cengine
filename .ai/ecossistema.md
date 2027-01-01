# Retrato do ecossistema

Onde estamos, somando todos os repositórios.

> **Como manter:** atualizar a parte "Hoje" ao fechar cada ciclo, junto com a revisão
> de saúde (ADR 0004, Emenda 1), aqui e no `ecossistema.html`, que mostra o mesmo.
> A parte "Os 13 jogos 2D" é histórico e não muda mais.

**Última atualização:** 2027-01-01, ao fechar o ciclo dos inimigos em grupo.

---

# Hoje: a engine 3D

Desde 2026-12-27 a engine cresce por um **jogo-alvo**
([ADR 0004](decisions/0004-evoluir-por-jogo-alvo.md)), e não mais por código repetido em
dois jogos. Cada recurso ganha uma cena no `diorama` e só então chega à arena.

## Os repositórios em uso

| repo | papel | estado |
|---|---|---|
| `cengine` | a engine, sem nada gráfico | 0.50.0, 14 módulos, 507 testes |
| `platform-theforge-common` | o casco: janela, desenho 2D e 3D, animação, som | 0.56.0, 94 testes |
| `diorama` | a bancada: uma cena por recurso | 25 cenas, 91 testes |
| `arena` | o jogo-alvo | oito fases, de cima ou pelos olhos do guerreiro, 121 testes, e um robô que joga todas |
| `The-Forge` | a biblioteca gráfica, de terceiro | só leitura |

**Parados:** `vigil`, `fold` (o 14º jogo, sem terminar), `creative-lab` e
`entity-behavior-lab`. **Congelados:** os 13 jogos abaixo.

## O que cada ciclo entregou

| ciclo | `cengine` | casco | prova |
|---|---|---|---|
| base 3D | `camera3d` (0.16.0) | quadro aberto, malha, material, luz, esqueleto (0.16.0 a 0.25.0) | `diorama`, cena 1 |
| [3D até a arena](roteiro-3d.md) | `math3d`, `collision3d` (0.18.0) | descarga, sombra, transparência, partículas (0.26.0 a 0.28.0) | cenas 2 a 5, e a arena |
| [projéteis](roteiro-projeteis.md) | `sweep` (0.20.0) | luz pontual, rastro, achar a mão, mais objetos (0.29.0 a 0.31.0) | cenas 6 a 9, e os tiros da arena |
| [saúde do código](plano-de-saude.md) | perguntas sobre listas, `cengine.props` (0.21.0 e 0.22.0) | testes próprios, um lote 2D só, `Vec3`, malha dividida (0.31.2 a 0.34.0) | cena 0, e a tela igual |
| [fases](roteiro-fases.md) | nada, como previsto | soltar esqueleto e animação, pacote de recursos, cor de fundo por quadro, menos repetição no jogo (0.35.0 a 0.38.0) | cenas 4 e 11, e as três fases da arena |
| [altura](roteiro-altura.md) | `walk`: chão, queda e escada; `stepLag` (0.23.0 a 0.25.0) | nada, como previsto | cena 12, e a torre |
| [cenário](roteiro-cenario.md) | `scene3d`: ler um lugar de um arquivo (0.26.0) | `CenaDeArquivo`, e contar o que não carregou (0.39.0 e 0.40.0) | cena 13, e a cripta de pedra |
| [som](roteiro-som.md) | `audio3d`: com que volume e de que lado (0.27.0 a 0.27.2) | medir os quadros lentos; som com lugar, e som que se repete (0.41.0 a 0.42.1) | cena 14, a luta, as tochas e as músicas da arena |
| [animação em camadas](roteiro-camadas.md) | nada, como previsto | um osso e o que sai dele tocam outra animação; o tronco se vira sobre as pernas (0.43.0 a 0.44.1) | cena 15, e o guerreiro que luta andando |
| [luz e cor](roteiro-luz.md) | nada, como previsto | luz forte sem corte, halo, céu e chão, e o tempo da placa de vídeo (0.45.0 a 0.47.1) | cena 16, e a luz de cada fase da arena |
| [navegação](roteiro-navegacao.md) | `navigation3d`: por onde se anda, por onde ir, e perseguir (0.28.0 a 0.30.0) | nada, como previsto | cena 17, e os inimigos da arena |
| [rampa](roteiro-rampa.md) | bloco girado, rampa no `walk` e no mapa, e no arquivo de cena (0.31.0 a 0.33.1) | nada, como previsto | cenas 17 e 18, e a ladeira da arena |
| [chão que se move](roteiro-chao-que-se-move.md) | `carry`, `carryOrStop`: levar e empurrar; `NavMap::refresh` (0.34.0 a 0.37.0) | nada, como previsto | cenas 17 e 19, e o fosso da arena |
| [terreno](roteiro-terreno.md) | `Terrain`: andar, atirar e perseguir num morro, e lê-lo do arquivo (0.38.0 a 0.41.2) | nada, como previsto | cenas 17 e 20, e o vale da arena |
| [primeira pessoa](roteiro-primeira-pessoa.md) | `Look`, letras seguradas, ponteiro preso, `Bounds` (0.42.0 a 0.43.1) | o registro da trava, a sombra perto e longe, só o que se vê, e a conferência dos comandos (0.48.0 a 0.52.1) | cena 21, e a arena na tecla C |
| [pés na ladeira](roteiro-pes-na-ladeira.md) | `bend`: a perna que alcança; `Feet`: o chão de cada pé; `fromTo` (0.44.0 a 0.47.0) | `bendLimb` e `plantFeet`: dobrar a perna depois da animação (0.53.0 a 0.54.1) | cenas 22 e 23, e todos os corpos da arena, agora com joelhos |
| [inimigos em grupo](roteiro-grupo.md) | `separate`, `surround` e `takeTurns`: afastar, cercar e golpear por vez (0.49.0 e 0.49.1) | nada, como previsto | cena 24, e o cerco da arena |

Fora dos ciclos, em 2027-01-01: o [desempenho](../docs/desempenho.md) (`cengine` 0.48.0, casco 0.55.0), medido contra outras engines. No mesmo dia, na 0.50.0 e no casco 0.56.0: os [corpos soltos](../docs/fisica.md), a
[medida de todo jogo](../docs/medir.md), e o [AGENTS.md](../AGENTS.md), para usar tudo sem ler o código.

## Fichas de uso

Uma por ferramenta, a partir do ciclo da luz: [luz e cor](../../platform-theforge-common/docs/luz-e-cor.md),
[navegação](../docs/navegacao.md), [colisão](../docs/colisao.md), [primeira pessoa](../docs/primeira-pessoa.md),
[pés no chão](../docs/pes-no-chao.md), [inimigos em grupo](../docs/grupo.md),
[sombra](../../platform-theforge-common/docs/sombra.md) e
[quando algo dá errado](../../platform-theforge-common/docs/quando-algo-da-errado.md).
As ferramentas mais antigas ainda não têm.

## O que está aberto

- **`cengine` 31 e 32:** a borda da `collision2d` e o vocabulário das portas. Têm
  proposta escrita. A **22** é da época dos jogos 2D.
- **Casco 19, 21 e 23:** o modo de conferência, os globais e o que o `.props` exige. A 21 é a maior reforma, e nada depende dela.
- **A trava da placa no passe de sombra:** casco 50, contornada na 0.55.1. A causa não foi provada.
- **O próximo ciclo:** por escolher.

---

# Os 13 jogos 2D (histórico, até 2026-08-03)

O texto daqui para baixo é o retrato de quando a engine crescia pelo código repetido em
dois jogos (ADR 0002). Fica como foi escrito: "hoje", "aberto" e "próximo" são daquela
data. Os vetos continuam valendo.

## Os repositorios

| repo | papel | estado |
|---|---|---|
| `cengine` | a engine | 28 tasks, 7 modulos, 18 releases, 3 ADRs |
| `platform-theforge-common` | casco Windows/The-Forge | 8 tasks, todas done, 13 releases |
| `The-Forge` | dependencia externa (D3D12) | vendorizada |
| `creative-lab` | orquestrador criativo (arte 2d, audio, 3d) | ex-`2d-art-lab`; nucleo neutro + pack `2d-art`; usado 1x (menu do Star Force) |
| 13 jogos | consumidores de validacao | 191 commits somados |

## Os jogos

| # | jogo | commits | ultimo | cengine | testes | fronteira que ele provou |
|---|---|---|---|---|---|---|
| 1 | 8puzzle | 52 | 07-18 | 0.5.0 (congelado) | 2 | routing, modo hospedado |
| 2 | spaceinvaders | 16 | 07-15 | 0.5.0 (congelado) | 2 | sprites, colisao (1a evidencia) |
| 3 | asteroids | 16 | 07-18 | 0.8.0 | 3 | colisao (2a evidencia) |
| 4 | breakout | 12 | 07-17 | 0.8.0 | 3 | porta de input, audio (1a) |
| 5 | mario-bros | 11 | 07-17 | 0.9.0 | 5 | audio (2a), camera (1a), anim (1a) |
| 6 | zelda | 10 | 07-19 | 0.10.0 | 5 | camera (2a), anim (2a), IA que navega |
| 7 | starforce | 14 | 07-22 | 0.10.0 | 7 | massa de entidades, roteiro por scroll |
| 8 | delve | 11 | 07-28 | 0.10.0 | 4 (64 casos) | pilha de camadas, jogo por TURNOS |
| 9 | bulwark | 9 | 07-28 | 0.13.0 | 4 (52 casos) | **MOUSE** (1o do ecossistema), economia, pilha VALIDADA |
| 10 | tactics | 11 | 07-30 | 0.14.0 | 4 (65 casos) | **iniciativa e orcamento de acao**; jogo so de PONTEIRO; 1o pathfinding |
| 11 | klondike | 10 | 07-31 | 0.14.0 | 4 (40 casos) | **o ARRASTAR**; informacao ESCONDIDA; o 1o UNDO do ecossistema |
| 12 | counter | 10 | 07-31 | 0.14.0 | 5 (71 casos) | **consequencia ATRASADA**; persistencia de PARTIDA; os tres leitores |
| 13 | cue | 9 | 08-03 | 0.15.0 | 6 (75 casos) | **a RESPOSTA de colisao** (MTV pela normal); o jogador que so ASSISTE |

O 8puzzle tem 52 commits porque apanhou junto com a engine nascendo. Do
terceiro em diante o custo estabiliza em ~11-16 commits por jogo — e isso e a
medida mais direta do que a plataforma economiza.

**O Bulwark e o mais barato de todos (9 commits) sendo o de mais fronteiras
novas.** Ele estreou o mouse, estreou economia e ainda produziu SETE releases
de lib. Custou menos porque nao improvisou: tres das extracoes ja estavam
decididas antes da primeira linha, e o resto do jogo consumiu engine pronta.

O Tactics manteve o patamar (11 commits) com o dominio mais denso do
ecossistema — 65 casos de teste, contra 52 do Bulwark e 64 do Delve.

O Klondike custou 10 commits e **nao promoveu nada** — o primeiro jogo a
fechar com placar zero. Entregou tres ACHADOS em vez de codigo, e dois deles
so eram alcancaveis pelas fronteiras dele (um gesto com duas pontas, e o
primeiro desfazer do ecossistema).

O Counter tambem custou 10, com o dominio mais denso desde o Tactics (71 casos)
— e foi o primeiro jogo escolhido por uma DIVIDA precisa. **Ele a pagou
corrigindo a pergunta**, o que vale mais que o codigo que teria produzido.

**O Cue e o mais barato desde o Bulwark (9 commits)** e tem o dominio mais denso
do ecossistema (75 casos). Foi o primeiro escolhido por um EIXO em vez de uma
divida — e a licao dele e que **o eixo estava errado** (ver "O que esta aberto").
Custou pouco porque a promocao que ele carregava ja estava desenhada por escrito
antes da primeira linha, e porque nao improvisou: a forma obvia que erra foi
nomeada no plano e apareceu ja no segundo degrau.

## A engine, por natureza de task

| faixa | natureza | done | abertas |
|---|---|---|---|
| 01-09 | higiene e estrutura interna | 9 | 0 |
| 10-16 | arquitetura do loop e do routing | 7 | 0 |
| **17-28** | **candidatas vindas dos jogos** | **11** | **2** |

A ultima linha e a que importa para julgar o filtro de promocao: **das 12
candidatas nascidas em jogos, 11 subiram** — e as duas que restam nao esperam
mais consumidor: a 18 espera DESENHO, e a 22 acabou de ser **redesenhada** pelo
Cue (uma metade fechou em negativo, a outra tem API pronta e 1/2).

## Quem pariu cada modulo

```
0.6.0   routing / FlowRouter   <- 8puzzle
0.6.0   IWindowManager         <- 8puzzle + spaceinvaders
0.7.0   collision2d            <- spaceinvaders + asteroids
0.8.0   input (porta)          <- breakout
0.9.0   audio (porta)          <- breakout + mario
0.10.0  camera2d               <- mario + zelda  (codigo identico linha a linha)
0.10.0  anim                   <- mario + zelda
0.11.0  routing/SceneStack     <- delve (escreveu) + bulwark (validou)
0.14.0  grid2d                 <- delve (ida) + bulwark e tactics (ida e volta)
0.14.0  input/Mouse            <- bulwark + tactics  (o 2o nao pediu mudanca
                                  nenhuma na API do 1o — o sinal mais forte)
0.15.0  input/Mouse: drag      <- klondike + cue  (o mesmo sinal, de novo: as
                                  duas leituras, os quatro campos, zero pedidos)
0.12.0  anim: loop/finished    <- starforce + bulwark
0.13.0  IWindowManager::       <- o X da janela: buraco de CONTRATO, achado
        shouldClose()             jogando o bulwark, valia para os 9 jogos
```

No casco: `ForgeUi`, `ForgeLineUi`, `ForgeSpriteUi` (0.1-0.4), depois
`forgeaudio` e `Write-Dds` (0.5.0, validados pelo zelda), o **mouse** (0.6.0)
e o `Paint.ps1` (0.7.0, extraido de 5 copias a mao) — os dois do bulwark. Na
0.9.0 o mouse SAIU daqui para a engine, e na 0.12.0 o ARRASTAR fez o mesmo
caminho: a ponte voltou a so capturar, e nenhum jogo mudou uma linha nas duas
vezes.

**Nenhum modulo subiu com menos de dois jogos.** Varios subiram porque o
codigo ja era literalmente igual nos dois — a duplicacao apareceu sozinha e
foi recolhida.

## O que esta aberto

**As duas TASKS abertas nao esperam mais consumidor — esperam outra coisa.** As
duas candidatas NOVAS, essas sim: uma evidencia cada.

- **18 (roteamento espacial do clique)** — dois consumidores ja bateram
  (bulwark e tactics) e resolveram com contornos de FORMATOS DIFERENTES. Isso
  nao e "falta evidencia": e sinal de que o PROBLEMA esta maduro e a solucao
  nao. E a correcao obvia (o `input()` reportar consumo) **nao funcionaria
  sozinha**, porque o input e PUXADO de uma fila global — numa cascata, a
  primeira camada a olhar comeria o clique antes de decidir que nao era dela.
  Espera um desenho que resolva as metades juntas — e o **Klondike apostou
  nela e perdeu**: sobreposicao INTRA-superficie (doze pares de cartas se
  cobrindo) resolve em nove linhas com um dono so, e ele nem usa `SceneStack`.
  Em compensacao produziu um argumento novo, e ele aponta CONTRA a solucao
  imaginada: **hit-testing tem DIRECAO** — a area de acerto do mesmo objeto
  difere se o input esta PEGANDO (mira uma carta) ou SOLTANDO (mira uma
  pilha). "Sob o ponto" nao e uma pergunta unica: depende do PAPEL, que e
  vocabulario do jogo. A metade da POSICAO fechou com a task 27 (0.14.0);
  restam a cascata, o input-puxado, e agora o papel.
- **22 (resolucao de colisao / MTV)** — **REDESENHADA pelo Cue (2026-08-03):
  a task estava MAL FORMULADA.** Ela era tratada como "2/2 para eixo-separado, 0
  para MTV", como se fossem duas estrategias concorrentes para o mesmo contato. O
  Cue usa **as duas, no mesmo passo, e as duas estao certas** — contra tabelas
  resolve eixo a eixo (duas restricoes independentes, normais que SAO os eixos);
  entre bolas, pela normal (uma normal so, quase nunca um eixo).

  > **O erro nunca foi usar os eixos: foi usa-los quando a normal nao e um
  > deles.** Nao ha escolha de estrategia a fazer — a GEOMETRIA decide.

  Ela vira duas. A **22b** (penetracao AABB) fecha em NEGATIVO: mario e zelda nao
  querem MTV e nunca quiseram. A **22a** (`contact()` para circulos) fica **1/2,
  com API desenhada** — e o recorte mudou de nome: o que falta nao e "resolucao"
  (que e politica), e sim **deteccao que devolve o suficiente para o jogo
  responder**. O `intersects(Circle, Circle)` calcula o vetor entre os centros e
  a distancia **e joga os dois fora** para devolver `bool`.

**Uma candidata esperando o SEGUNDO consumidor:** nenhuma. As duas que estavam
aqui SUBIRAM: a **mascara ASCII** virou o `Paint-Mask` (common 0.11.0, com o
Counter), e o **vocabulario de DRAG** virou a task 28 (cengine 0.15.0 + common
0.12.0, com o Cue). As duas pelo mesmo caminho, e nenhuma com uma segunda copia
manual pelo meio.

## O que foi levantado e MORTO, com argumento

- **Pool de efeitos transitorios** (revisao do Bulwark): parecia 2/2, mas a
  duplicacao real ja tinha subido na 0.12.0. Sobraram ~6 linhas de
  `std::vector`, e nem iguais. *Uma promocao bem feita esvazia a proxima
  candidata.*
- **Busca em largura sobre grade** (revisao do Tactics): o primeiro
  pathfinding do ecossistema, mecanismo puro e testavel — e vetado, porque os
  dois jogos com IA que navega **recusaram pathfinding por escrito no proprio
  codigo** (zelda `World.cpp:394`, delve `Dungeon.cpp:268`). Nenhum deixou de
  fazer por preguica: os dois DECIDIRAM que perseguicao gulosa era o
  comportamento certo — no Delve, encalhar e ate ferramenta do jogador. Nao e
  "ainda nao ha dois": e "o segundo caso existe e escolheu o contrario".
  **Veto retirado pelo dono em 2026-12-29**: a arena escolheu usar caminho.
  Veja o [roteiro da navegacao](roteiro-navegacao.md).
- **Interpolacao / tween** (revisao do Counter): a arte do 12o jogo pediu mover
  algo visual gradualmente ate um alvo, e o `cengine::anim` nao serve (ele e
  clipe de QUADROS). Vetada pelo mesmo formato do pathfinding — **o segundo caso
  existe e escolheu o contrario**: mario e zelda **recusaram lerp por escrito**
  (`camera/Camera.h`), e o tactics recusou animacao inteira. Zero
  implementacoes, tres recusas. **O achado vale mais que o veto:** mundo
  continuo nao precisa de tween porque ja E tween — quem precisaria sao os jogos
  DISCRETOS, onde o estado da SALTOS. Logo, interpolacao e **a primeira coisa da
  metade de MUNDO que um jogo discreto pediria**. **O Cue confirmou a previsao
  pelo lado apontado** (2026-08-03): o jogo mais continuo do ecossistema nao tem
  uma linha de tween. Zero implementacoes, QUATRO recusas — e registrar uma
  previsao que se confirma vale tanto quanto registrar uma promocao.
- **Undo por snapshot** (revisao do Klondike): o `Game` e mesa +
  `std::vector<Table>`. Morre por dois motivos, e o primeiro ja era lei da casa
  — *se nao da para descrever a candidata sem citar `std::vector`, e biblioteca
  padrao*. **O segundo e melhor: a parte dificil nao e o container, e decidir O
  QUE entra no snapshot** — a mesa entra, o historico nao, os eventos nao. Nada
  disso esta no container. Evidencia 1/11: nenhum outro jogo tem desfazer.

## A outra peneira: vetadas como politica

Dez candidatas foram explicitamente recusadas por serem **vocabulario de
jogo**, com a marca "nao reabrir sem argumento novo":

`Recordes` · `PlaySession` · `Wrap-around/toro` · `Fisica de plataforma` ·
`Events por quadro` · `Formatacao de tempo` · `Cooldown do som de tiro` ·
`Busca em largura sobre grade` · `Resultado com motivo` ·
`Interpolacao / tween`

O `Cooldown do som de tiro` entrou fechando **2/2** (starforce previu, bulwark
confirmou) e mesmo assim **nao sobe**: quantos tiros por segundo o ouvido
aguenta e politica de APRESENTACAO. Registrar que uma previsao se confirmou
importa tanto quanto registrar uma promocao.

O `Events por quadro` e o caso mais instrutivo: zelda e Delve tem os dois, na
mesma forma (struct de bools). **Passa no criterio 2 e morre no criterio 1** —
dois consumidores nao salvam uma abstracao cujo conteudo e nome de coisa do
jogo. O bulwark deu a ele uma REGRA, paga com bug: **quem para de atualizar
tambem tem de parar de reportar**. E o **tactics mostrou que aquilo era o
SINTOMA**: a causa e o tempo de vida do evento estar amarrado ao RELOGIO.
Sendo por turnos, ele nao tem `update` — entao os eventos acumulam e a LEITURA
os consome, e o problema deixa de ser POSSIVEL em vez de evitado. A regra sobe
um nivel:

> O tempo de vida de um evento deve estar amarrado a **leitura**, e nao ao
> relogio. Quando depender do relogio, vale o corolario do bulwark.

A nova nao substitui a antiga — **diz quando cada uma vale**. Amarrar a leitura
custa UM LEITOR SO; com dois, limpar no relogio volta a ser o certo. Nenhuma
das duas vira tipo da engine.

**E o Klondike acrescentou a segunda metade** (2026-07-31), que so um jogo com
UNDO podia achar: nao basta amarrar a leitura — **o evento tambem tem de viver
FORA do que se copia.** A mesa e o que o snapshot guarda; um evento dentro dela
seria restaurado junto, e o som que acabou de acontecer sumiria porque a copia
foi tirada ANTES dele.

> O tempo de vida de um evento deve estar amarrado a **leitura**, e o evento
> deve viver **fora do que se copia**.

Dito curto: **o undo restaura o ESTADO; ele nao desfaz o PASSADO de quem esta
ouvindo.** O Counter bateu no mesmo problema pelo outro lado (o `Day` que a noite
DESTROI), e a frase que cobre os dois e mais curta: **o evento nao mora no que
nao sobrevive ao leitor.**

**E o Counter FECHOU a discussao, corrigindo a pergunta** (Emenda 2c,
2026-07-31). Ele foi escolhido para testar se o desenho aguenta TRES leitores
com tempos de vida diferentes, e a resposta nao foi "aguentou" nem "quebrou":

> O relatorio le ESTADO — ele nao PODE ler evento sem duplicar o dominio. O som
> e o feed querem o MESMO instante, e por isso sao UM leitor com dois usos.

Do que sai a regra: **tempo de vida diferente e a assinatura de uma FONTE
diferente, e nao de um leitor a mais.** E o preco declarado desde o tactics muda
de natureza: *"um leitor so"* nunca foi limitacao — era a descricao de que existe
**um ponto de leitura**, e distribuir dali e de graca. A restricao real, essa
sim, e que duas leituras INDEPENDENTES do dominio no mesmo quadro nao funcionam.

O nono nome entrou na lista, com QUATRO aparicoes e sem virar tipo:
**resultado com MOTIVO** (`BuildResult`, `StepResult`/`ActionResult`,
`MoveResult`). A recusa carrega por que foi recusada, e a tela vira frase. Os
motivos SAO o jogo — `NeedsKing` nao significa nada fora da paciencia. Vale
registrar porque quatro aparicoes e mais do que varias candidatas promovidas
tiveram: **a repeticao de um PADRAO nao e a repeticao de um MECANISMO**, e
confundir os dois e como um deposito comeca.

**O Counter deu a esse idioma a sua EXCECAO**, na 6a e 7a aparicoes: `setPrice`
devolve `bool`, porque ha UM jeito so de falhar. A regra da casa nao e "sempre
enum": e **"o motivo importa quando ha mais de um"** — e a quinta aparicao de um
padrao e exatamente onde ele comeca a ser aplicado sem pensar.

## Leitura

O funil tem duas peneiras e as duas trabalham: o **criterio 2** (dois
consumidores) segura 2 candidatas hoje; o **criterio 1** (mecanismo x
politica) matou 10. Nenhum modulo entrou por especulacao.

E o Tactics mostrou o filtro respondendo TRES coisas diferentes no mesmo jogo:
a 26 subiu porque a copia era identica linha a linha; a 27 subiu por um motivo
melhor que contagem (**o 2o consumidor nao pediu nenhuma mudanca de API**); e a
18 nao subiu porque duas copias que DIVERGEM sao sinal de problema maduro e
solucao imatura. Um filtro que so soubesse contar teria promovido as tres.

**E o Cue corrigiu uma expectativa do proprio metodo** (2026-08-03). A revisao do
Counter tinha diagnosticado que a metade de MUNDO da engine (`collision2d`,
`camera2d`, `anim`, `grid2d`) dormia porque os tres ultimos jogos eram DISCRETOS,
e escolheu um jogo CONTINUO para acorda-la.

O jogo mais continuo que este ecossistema ja teve linkou **zero** dos quatro
modulos — e so UM foi rejeicao (`collision2d`, que responde em `bool`). Os outros
tres nao se aplicam: a mesa cabe na tela, uma bola nao tem quadros, e sinuca e o
oposto de uma grade.

> **"Continuo" nunca foi o eixo certo para prever o uso da metade de mundo.** As
> perguntas que predizem sao outras tres — *o mundo e maior que a tela? as coisas
> tem quadros? o espaco e discreto?* — e nenhuma tem a ver com continuo ou
> discreto.

Vale como licao de metodo, e nao so de engine: **uma previsao errada que se
descobre e mais barata que uma que nao se testa.** O eixo estava errado; o jogo
foi certo assim mesmo, porque foi ele que descobriu o erro.

O ponto cego conhecido: o metodo e enviesado para EXTRACAO, e por isso
estruturalmente cego para abstracao que so paga se desenhada antes de existir
(uma pilha de cenas e desse tipo). O contrapeso e a formula **"o proximo jogo
extrai, nao copia"**, que antecipa a extracao para o momento do segundo
consumidor em vez de esperar a segunda copia.

**O bulwark foi o teste dessa formula, e ela passou.** Ele nasceu devendo tres
extracoes ja prometidas por escrito e executou as tres DENTRO dos degraus, cada
uma no degrau que precisava dela — mais quatro correcoes que sairam de jogar.
Sete releases de lib em um jogo de oito commits. **A consequencia e que a
revisao final dele chegou vazia, e isso e o desenho funcionando, nao a peneira
apertada demais:** as promocoes aconteceram mais cedo. Foi a resposta a duvida
levantada na revisao do Delve ("nao estamos com regras rigorosas demais e
acabando nao levando nada?").

A pergunta que o ecossistema aprendeu a fazer antes de escolher o proximo
jogo, por causa disso, nao e "que genero falta?" — e **"que candidata parada
ele fecharia?"**. O bulwark foi escolhido porque convertia a task 18. Converteu.
O tactics foi escolhido para fechar tres, e fechou duas — com o parecer da
terceira valendo mais que a promocao teria valido.

**E aqui a pergunta chega ao seu limite, pela primeira vez.** Depois do
tactics nao sobra candidata que um jogo feche *por existir*: a 18 espera
DESENHO e a 22 espera um caso que quatro jogos com colisao nao produziram.
Escolher o 11o jogo por divida seria fingir que ha uma. O criterio precisa
mudar — e reconhecer isso em voz alta e mais util que forcar a pergunta velha.

**O klondike foi escolhido por esse criterio novo** (o pior caso de input com
ponteiro) e com uma APOSTA registrada no lugar de uma divida: a de que N alvos
sobrepostos numa tela so produziriam o desenho da 18. **A aposta errou, e o
erro estava na propria frase** — "numa tela so" e exatamente o que faz aquele
nao ser o problema da 18. Sobreposicao dentro de uma superficie e desenho;
entre camadas e arquitetura; sao homonimos.

Fica a licao de metodo: **uma aposta so vale se a frase que a enuncia
sobreviver ao jogo.** Ainda assim o degrau nao foi perdido — foi ele que
produziu o achado da DIRECAO do hit-testing, que nenhum jogo de clique simples
poderia ter dado.

**E a pergunta antiga voltou a ter resposta** depois do tactics, porque os dois
jogos anteriores declararam o MESMO preco: **dois leitores de evento.** "A leitura consome" foi escolhido duas vezes com o preco
explicito — *um leitor so; a segunda leitura ve vazio* — e nas duas o leitor
era a cena, traduzindo em som. Um jogo com dois leitores (som + log de acoes,
som + replay, som + estatistica) decide se o desenho aguenta. E o caso que
falta para fechar a discussao dos eventos, aberta desde o bulwark.

**O counter foi esse jogo, e fechou a discussao — corrigindo a pergunta.** Nao
eram tres leitores de evento (ver a peneira de politica). Isso e o segundo caso
em dois jogos de uma escolha por DIVIDA dar certo, e vale registrar o formato:
**a divida precisa ser uma FRASE testavel**, e nao um genero. A do klondike era
uma aposta sobre sobreposicao e errou; a do counter era um preco declarado duas
vezes com as mesmas palavras, e ela produziu uma correcao que vale para todos os
jogos futuros.

**E a pergunta para o 13o jogo nao e uma divida — e um EIXO.** Depois de tres
jogos discretos seguidos (tactics, klondike, counter), o que o ecossistema nao
visita ha muito tempo e o **movimento continuo** — que e justamente onde moram
as candidatas mais antigas (a 22, e o resto da metade de mundo, que agora se
sabe ter sido construida por jogos continuos). Um jogo continuo com colisao de
verdade fecharia a 22 ou a mataria com argumento, e diria se essa metade
envelheceu bem depois de tres jogos sem uso.

Um contraponto que o tactics deixou, util para a proxima escolha: **um jogo
completo pode NAO USAR modulos disponiveis, e isso e informacao, nao lacuna.**
Ele ignorou `anim` (um tabuleiro por turnos nao anima) e `collision2d` (celulas
inteiras nao fazem geometria). Medir um modulo por quantos jogos o linkam
mediria a coincidencia de generos, e nao a qualidade do corte.

**O klondike levou esse contraponto ao extremo, e com isso desenhou a forma da
engine.** O dominio dele nao linka NENHUM modulo, e o jogo inteiro usa quatro:
`core`, `routing`, `input`, `audio`. Ficaram de fora os QUATRO modulos de mundo
2D, cada um por um motivo proprio — `collision2d` (paciencia nao faz geometria:
e retangulo contendo ponto), `camera2d` (a mesa cabe na janela), `anim`
(segundo jogo seguido sem animacao) e `grid2d` (as pilhas tem geometria, mas o
leque avanca 30px e a carta mede 44px: elas se cobrem, e grade regular seria a
abstracao errada).

> A engine tem uma metade de **MUNDO** (colisao, camera, animacao, grade) e uma
> metade de **APLICACAO** (loop, routing, input, audio). Os tres ultimos jogos
> usaram quase so a segunda.

Nao e lacuna de nenhum lado — e previsao de onde as proximas candidatas devem
aparecer.

**O counter explicou POR QUE**, e a explicacao parecia melhor que a observacao: a
metade de mundo foi construida por jogos CONTINUOS, e os tres ultimos eram
DISCRETOS. Foi tentando animar uma fila que isso ficou visivel — o que aquele
jogo queria era INTERPOLACAO, e o `anim` da engine e clipe de quadros.

**E o Cue mostrou que a explicacao estava errada** (2026-08-03). Ele e o jogo
mais continuo do ecossistema e linkou **zero** dos quatro modulos, com so UMA
rejeicao de verdade. A metade de mundo nao responde "a uma pergunta que jogos
discretos nao fazem" — ela responde a **tres perguntas independentes**, e nenhuma
delas e sobre ser continuo:

| pergunta | modulo | ultimo jogo que a fez |
|---|---|---|
| o mundo e maior que a tela? | `camera2d` | zelda (6o) |
| as coisas tem quadros? | `anim` | zelda (6o) |
| o espaco e discreto? | `grid2d` | tactics (10o) |
| dois corpos se tocam? | `collision2d` | starforce (7o) |

Sete jogos sem as duas primeiras. **O 14o jogo com mundo maior que a tela e
personagens animados acorda as duas de uma vez** — e, se tiver colisao circular,
fecha a 22a de quebra.

## Referencias

- [ADR 0001](decisions/0001-modular-core-vs-modules.md) — core x modulos
- [ADR 0002](decisions/0002-criterio-de-promocao-anti-deposito.md) — os tres
  criterios de promocao (o filtro anti-deposito)
- [ADR 0003](decisions/0003-consumidores-estacionados-documentacao-viva.md) —
  jogo congelado como documentacao viva
- [ADR 0004](decisions/0004-evoluir-por-jogo-alvo.md) — o jogo-alvo, e a segunda cópia
- [`.ai/task/README.md`](task/README.md) — o ledger de candidatas e os sweeps
  por jogo
