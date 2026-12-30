# Revisão de saúde do código — cengine e casco

- **Feita em:** 2026-12-28, sobre a `cengine` 0.20.1 e o casco 0.31.1
- **Estado:** conferido pelo dono. O que fazer está no [plano](plano-de-saude.md)
- **Pergunta:** estamos escrevendo a mesma coisa em dois lugares?

Lidos: quase todo o código da `cengine` e a parte de desenho e animação do casco.
Ficaram de fora o áudio, as ferramentas e parte do `ForgeUi` e da janela.
O `diorama` e a arena entraram como prova: o que eles copiam é o que falta nos
outros dois. Um detector procurou trechos iguais ignorando os nomes, e cada caso
abaixo foi conferido no código.

## Resumo

A **`cengine` está saudável**: módulos pequenos, testados, sem ciclo entre eles, e
só dois avisos de `-Wall -Wextra`, sem defeito por trás (ver a task 36). A
duplicação que preocupa está no **casco**, e vem de três causas:

1. **as pontes de desenho nasceram por cópia** (S1);
2. **o casco não conhece o `Vec3` da engine** (S2);
3. **a engine responde por uma forma, e o jogo sempre pergunta por várias** (S3).

## Duplicação que já custou, ou vai custar, dois consertos

### S1. As pontes de linha e de sprite são o mesmo arquivo — ALTO

`ForgeLineUi.cpp` e `ForgeSpriteUi.cpp` dividem 184 linhas idênticas (de 293 e
281, sem contar comentários, mas contando chaves), depois de trocar os nomes. Iguais: buffer por quadro, estado,
mistura, carga, descarga, `begin`, `flush` e a conta de pixel para tela.

**O custo já aconteceu.** Quatro consertos foram feitos uma vez em cada um:

- zerar o ponteiro depois de remover;
- avisar uma vez por execução, e não por quadro;
- recusar desenho fora do quadro;
- contar o que foi descartado: a linha ganhou na 0.14.0, e o sprite só depois.

O `ForgeBillboard.h` repete parte da receita, com outra forma de escrever no buffer.

**Saída:** uma peça interna, "lote de vértices do quadro", com buffer, contagem,
teto e aviso. As pontes ficam só com o vértice e o pipeline delas. A API não muda.

### S2. Três tipos de vetor, e conversão à mão entre eles — ALTO

A engine usa `Vec3`, o casco recebe `float[3]`, e por dentro usa o `vec3` do
The-Forge. Consequências:

- a função `copiar` (`Vec3` para `float[3]`) é igual na arena e no `diorama`;
- `SombraDirecional.h` refaz à mão produto vetorial, normalização e produto escalar,
  que a `math3d` já tem e testa;
- `Particulas.h` e `LuzesPontuais.h` fazem conta de vetor componente a componente.

É a causa por trás de parte do que parecia "falta um ajudante".

**Saída:** o casco aceitar `math3d::Vec3` nas APIs 3D. **Precisa de decisão:** ele
passaria a exigir a `math3d` de quem usa o 3D. Hoje já exige `core` e `input`. Os
jogos 2D não podem ser afetados. Está ligado à task 32 da `cengine`, ainda aberta.

### S3. "Qual destas formas toca primeiro" — ALTO

O laço existe sete vezes: duas na arena (`atirar`, `voar`) e cinco no `diorama`. E a
própria engine escreve duas vezes o "fica com o mais perto" (`Raycast.cpp` e
`Sweep.cpp`). As cópias de fora **já não são iguais**: no empate, umas ficam com a
primeira forma e outras com a última. Ninguém escolheu isso.

**Saída:** `sweep` e `raycast` recebendo uma lista de caixas, como o `slide` já faz,
com a regra do empate escrita e testada.

### S4. Quem usa a engine lista os `.cpp` dela à mão — MÉDIO

A arena lista 10 arquivos da `cengine` no `.vcxproj`, e o `diorama`, 10. Um `.cpp`
novo na engine quebra o link dos dois até alguém editar os dois. **O casco já resolveu
isto para si**, com o `TheForgeCommon.props`; a engine não tem o equivalente.

**Saída:** um `cengine.props`, com módulos opcionais. É a task 30, que foi fechada
para os 12 jogos, mas o motivo vale para os consumidores novos.

### S5. Shaders com e sem esqueleto — MÉDIO

`mesh.vert.fsl` e `mesh_skin.vert.fsl` são iguais fora a pose, e o par da sombra
também. A pose já está num arquivo só; falta o que vem depois dela: posição, normal,
tangente e UV. Um efeito novo no vértice hoje se escreve duas vezes.

**Saída:** mover a parte comum para um `.h.fsl`, como foi feito com a pose.

### S6. Duas portas para carregar um esqueleto — MÉDIO

`forgeanim::loadRig` e `forgeskeleton::loadSkeleton` leem o mesmo `.ozz`, cada um com
a sua cópia e a sua checagem. Mostrar o esqueleto de um boneco animado carrega o
arquivo duas vezes.

**Saída:** o `forgeskeleton` receber o esqueleto que o `forgeanim` já carregou.

### S7. Repetições pequenas — BAIXO

- "Vaga mais geração" existe duas vezes: `TabelaDeRecursos` e os atores do `forgeanim`.
- `enterOverlay` e `returnToScene` diferem só na profundidade.
- O material de cor simples e o HUD de retângulo são escritos pelos jogos.

## Parecido, mas NÃO deve ser unido

- **`collision2d::Aabb` e `collision3d::Aabb`**: posição e tamanho num, mínimo e
  máximo no outro. Mudam por razões diferentes.
- **As cenas do `diorama`** repetem estrutura entre si. Cada uma precisa ser lida
  sozinha, e esse é o papel delas.
- **`Keyboard` e `Mouse`** têm filas parecidas, de poucas linhas cada.
- **A inversa 4x4** da `camera3d` é o trecho mais repetitivo da engine, e é só a
  fórmula. Deve mudar de endereço, para a `math3d`, e não de forma.

## Organização

### O1. `ForgeMesh.h` tem 1573 linhas — MÉDIO

Junta estado, carga, pipelines, fila, sombra e API. Só o `load` tem 260 linhas. O
motivo de ser um cabeçalho único (cada `.cpp` novo quebrava os jogos) acabou na
0.20.0 **só para quem usa o `.props`**: os projetos antigos ainda listam os `.cpp` à
mão. Dá para dividir sem mudar a API, desde que em cabeçalhos.

### O2. O casco não tem teste nem CI próprios — MÉDIO

As cinco peças testáveis dele são testadas no `diorama`. Uma mudança no casco só é
conferida se alguém rodar o outro repositório contra a versão certa.

### O3. Ligar uma ponte nova exige mexer em seis pontos — BAIXO

O `TheForgeWindowManager.cpp` chama cada ponte em `init`, `load`, `begin`, fim do
quadro, `unload` e `exit`. Esquecer um não dá erro de compilação.

### O4. Estilo misturado — BAIXO

Duas formas de chaves na engine, e nomes em português no meio da API em inglês
(`degenerada`, `naPilha`). Não há `.clang-format`, e o CMake não liga avisos.

### O5. Comentário demais em alguns arquivos — BAIXO

Em oito arquivos do casco há mais comentário que código, boa parte contando a
história de versões antigas. Essa história já está nas tasks e no CHANGELOG, e no
código envelhece sem ninguém notar.

## Defeito encontrado no caminho

### D1. Um atlas que não existe derruba o jogo — ALTO, só em jogo com sprites

`ForgeSpriteUi.cpp` lê `gAtlasTexture->mWidth` sem conferir se a textura carregou. Com
o arquivo ausente o ponteiro é nulo. E a leitura acontece antes da espera pela carga,
o que a revisão de setembro já suspeitava (3.10). Visto pela leitura, **não
reproduzido**.

## O que já estava aberto e continua valendo

Casco: 19, 21 (o casco é um punhado de globais), 22 e 23. `cengine`: 31 e 32. A 21 é a
maior reforma e **não precisa** vir junto: nada acima depende dela.

## Ordem sugerida, para o plano

| etapa | itens | por quê |
|---|---|---|
| 1 | S3 e a inversa na `math3d` | só engine, com teste automático, e já paga na arena |
| 2 | O2 | rede de segurança antes de mexer no casco |
| 3 | S1 com D1 | a maior duplicação |
| 4 | S2 | depende da decisão sobre a `math3d` |
| 5 | S5, S6 e O1 | mexem na mesma parte |
| 6 | S4 | muda o build dos consumidores, melhor sozinha |

O3, O4, O5 e S7: resolver ao passar pelo arquivo, sem etapa própria.

## Uma regra para não voltar

Hoje a regra pergunta "quantos jogos usam?". Falta perguntar "**se isto tiver um
defeito, em quantos lugares eu conserto?**". Proposta: ao escrever a segunda cópia,
unir, ou anotar no código por que são diferentes. E repetir esta revisão ao fechar
cada ciclo, com o detector.

## O resultado (2026-12-28, `cengine` 0.22.0 e casco 0.34.0)

O mesmo detector, nas duas pontas do plano. Ele mora em
[`tools/copias.js`](../tools/copias.js):

```
node tools/copias.js ../cengine@0.20.1 ../platform-theforge-common@0.31.1
node tools/copias.js ../cengine ../platform-theforge-common
```

Os números são símbolos (palavras e pontuação do código) que também existem em outro
arquivo, em trechos de 45 ou mais, ignorando nomes e valores.

| | antes | depois |
|---|---|---|
| casco inteiro | 4149 (13,6%) | 3149 (10,4%) |
| `ForgeLineUi.cpp` com `ForgeSpriteUi.cpp` (S1) | 890 | 268 |
| `mesh.vert` com `mesh_skin.vert` (S5) | 116 | 57, só as entradas |
| `mesh_skin.vert` com `mesh_skin_sombra.vert` (S5) | 79 | 48, só as entradas |
| `cengine` inteira | 536 (3,6%) | 553 (3,7%) |

O detector não vê S2, S4 e S6: eram conversões, listas de build e um arquivo lido duas
vezes. As provas deles estão nas tasks 31 e 32 do casco e na 37 da `cengine`.

**O que sobrou, lido par a par, não é conta repetida.** São tabelas de campos do
The-Forge (layout de vértice, mistura) e as entradas dos shaders de malha, linha,
sprite e partícula, cada uma com os valores dela. Na `cengine` são cantos de caixa postos em
vetores, de poucas linhas. O fogo é igual no `diorama` e na arena, e está anotado nos
dois: a aparência é de cada um.

---

# Segunda revisão, ao fechar o ciclo das fases (2026-12-28)

Sobre a `cengine` 0.22.0, o casco 0.37.0, e a arena com três fases. Lidos desta vez o
som, o texto e a janela do casco, que a primeira deixou de fora, e as regras da arena.

| | fim da primeira | agora |
|---|---|---|
| `cengine` | 3,7% | 3,7% |
| casco | 10,4% | 9,6% |
| arena, dentro dela mesma | não medido | 0% |

**O ciclo não trouxe cópia nova para o casco.** O som, o texto e a janela não têm cópia
entre si, e a leitura não achou defeito neles.

## O detector não viu o principal

A arena marca 0%, e a `Partida` repetia quatro blocos de regra: o recuo de quem apanha,
a ação que acontece no meio de um golpe, o passo na direção de alguém e o tempo sem
apanhar de novo. O `copias.js` compara arquivo com arquivo, e não um arquivo com ele
mesmo. **Unidos**, e 200 partidas sorteadas em cada fase saíram iguais, bit a bit.

## Na divisa do casco com quem o usa

| | o que se repete | onde |
|---|---|---|
| T1 | abrir e fechar os subsistemas do The-Forge, e a **ordem** disso | `main` do `diorama` e da arena (e dos jogos antigos) |
| T2 | converter a matriz da engine para desenhar | 20 chamadas de `deColunaMaior` nos dois |
| T3 | perguntar quanta memória de vídeo está em uso | `diorama` e arena |

- **T1 é o que mais importa.** Se a engine for destruída depois de os subsistemas
  fecharem, a memória é devolvida a quem já não existe. Cada `main` evita isso com um par
  de chaves e um comentário.
- **T2 é o resto do S2.** O casco já aceita o `Vec3`; falta a matriz.

**Feito no casco 0.38.0** (task 36 dele): o `SubsistemasDoForge`; `draw`, `drawSkinned` e
`setCamera` com a `Mat4` da engine, ao lado da forma antiga; e o `gpuMemoryUsed`.

## Parecido, e fica separado

- **A troca de cenário** da arena e da cena 11. A cena mede cada passo e mostra as duas
  ordens. O que era conhecimento do casco, esperar a GPU antes de carregar, foi escrito
  no `PacoteDeRecursos.h`.
- **O fogo** do `diorama` e o da arena, já anotado nos dois.
- **As cenas do `diorama`** entre si, pela razão da primeira revisão.

---

# Terceira revisão, ao fechar o ciclo da altura (2026-12-28)

Sobre a `cengine` 0.24.0, o casco 0.38.0, e a arena com quatro fases.

| | fim da segunda | agora |
|---|---|---|
| `cengine` | 3,7% | 3,2% |
| casco | 9,6% | 9,5% |
| arena, dentro dela mesma | 0% | 0,5% |

**O ponto cego foi fechado:** o `copias.js` agora compara cada arquivo com ele mesmo. A
porcentagem continua contando só arquivos diferentes, para se comparar com as anteriores.
Os pares novos foram lidos: são tabelas, casos de `switch` e avisos de limite, sem conta
repetida.

## O que se achou, e nenhum foi o detector

| | o que se repetia | o que se fez |
|---|---|---|
| U1 | a conta que suaviza a subida, no `diorama` e na arena. **Já diferiam:** a da arena errava no pouso | `stepLag`, na `cengine` 0.25.0 |
| U2 | a altura do degrau, na `Partida` e no `Caminho` da arena | uma só, na `Fase.h` |
| U3 | escolher o inimigo mais perto, na espada e no fogo | uma função, com o que difere por fora |

- **U1 durou um dia, e já tinha um defeito só de um lado.** É o caso que a Emenda 1 do ADR
  0004 descreve.
- **U2 é uma cópia de uma linha**, curta demais para qualquer detector: um número com o
  mesmo significado em dois arquivos. Só a leitura acha.

---

# Quarta revisão, ao fechar o ciclo do cenário (2026-12-29)

Sobre a `cengine` 0.26.0, o casco 0.39.0, e a arena com a cripta de pedra.

| | fim da terceira | agora |
|---|---|---|
| `cengine` | 3,2% | 2,8% |
| casco | 9,5% | 9,3% |
| arena, dentro dela mesma | 0,5% | 0% |

O detector não achou nada novo que valha unir: os pares são tabelas de fase, casos de
`switch` e declarações. Ele **não lê Python**, e foi lá que apareceu a repetição.

| | o que se repetia | o que se fez |
|---|---|---|
| V1 | desenhar imagem, relevo, material e caixas por script, na bancada do `diorama` e na cripta | `desenho_de_cena.py`, no `diorama` (etapa 4) |
| V2 | pôr um arquivo de cena na tela | `CenaDeArquivo`, no casco 0.39.0 (etapa 3) |
| V3 | o script que chama a si mesmo dentro do Blender, três vezes | `rodar_por_dentro`. Sem uma das opções, um script que quebra termina com sucesso |

V1 e V2 foram unidos **ao escrever a segunda cópia**, como manda a Emenda 1, e não na revisão.

## Parecido, e fica separado

- **`lerCena` do casco e `scene3d::readFile`.** Um lê pelo The-Forge, que sabe onde está a
  pasta do jogo; o outro, pelo caminho, para os testes e o robô. O leitor é o mesmo.
- **As malhas de caixas** do `gerar_modelos.py` e do `desenho_de_cena.py`: a primeira prende
  cada caixa a um osso e a uma cor da paleta; a segunda estende a textura.

## Visto, e deixado

- **O mesmo relevo é carregado três vezes na cripta**, uma por material: 700 KB a mais, de
  109 MB. Dividir texturas entre materiais só se paga com muito mais delas.
- **Duas conversões da mesma malha não saem iguais:** o conversor do The-Forge grava
  endereços de memória no cabeçalho, 18 a 36 bytes por arquivo. Quem comparar por hash vai
  estranhar.

---

# Quinta revisão, ao fechar o ciclo do som (2026-12-29)

Sobre a `cengine` 0.27.1, o casco 0.42.0, a arena com música e o `diorama` com 14 cenas.

| | fim da quarta | agora |
|---|---|---|
| `cengine` | 2,8% | 2,7% |
| casco | 9,3% | 8,7% |
| arena, dentro dela mesma | 0% | 0,0% |

| | o que se repetia | o que se fez |
|---|---|---|
| W1 | os acordes de cada música, no baixo e no acompanhamento | um campo da `Partitura`, e as vozes o seguem |
| W2 | a frase "trocar de cena", em 14 cenas do `diorama` | `palco::kTrocarDeCena` |
| W3 | onde ficam as tochas: a luz calculava, e o som calcularia de novo | uma lista por fase, unida ao escrever a segunda (etapa 4) |
| W4 | o volume da música, no jogo e no teste | `kVolumeDaMusica` |

- **W2 já tinha custado:** cada tecla nova pedia a mesma mudança em todas as cenas. O detector não
  a mostra, porque conta uma frase como um símbolo só.
- **W1 o detector apontou,** mas como tabela parecida. Só lendo se vê que são os mesmos acordes.

## Parecido, e fica separado

- **Os sons do `diorama` e os da arena:** as duas tabelas usam o mesmo `synth`, com receitas
  diferentes.
- **As duas chamadas de `hear` na arena:** a da luta pergunta uma vez, quando o golpe acontece; a
  das tochas, a cada passo.

---

# Sexta revisão, ao fechar o ciclo das camadas (2026-12-29)

Sobre a `cengine` 0.27.2, o casco 0.44.0, a arena em que se luta andando e o `diorama` com 15 cenas.

| | fim da quinta | agora |
|---|---|---|
| `cengine` | 2,7% | 2,7% |
| casco | 8,7% | 8,5% |
| arena, dentro dela mesma | 0,0% | 0,0% |

| | o que se repetia | o que se fez |
|---|---|---|
| X1 | o corpo, os ossos e as animações do boneco de caixas, na arena e na cena 15 | `boneco_de_caixas.py`, no `diorama` (etapa 1) |
| X2 | onde o corpo está e para onde aponta: ao desenhar e ao achar a mão | `corpoDe`, na arena (etapa 4). Separados, o fogo sairia de fora da mão |

Os dois foram unidos **ao escrever a segunda cópia**. A transição do corpo inteiro também não virou
uma segunda conta: ela é a camada com força zero.

## Parecido, e fica separado

- **As linhas que ligam o `PassoDoCorpo` ao ator,** na cena 15 e na arena: torcer, e tocar o passo ao
  contrário. A cena as mistura com as teclas de comparar. Um terceiro uso pede uma função no casco.
- **O ângulo de uma direção,** `atan2(x, z)`: oito vezes, entre o `diorama` e a arena. É uma linha, e
  trocar a ordem se vê na hora. Se aparecer num módulo da `cengine`, vira função da `math3d`.

---

# Sétima revisão, ao fechar o ciclo da luz (2026-12-29)

Sobre a `cengine` 0.27.2, o casco 0.47.0, a arena com uma luz por fase e o `diorama` com 16 cenas.

| | fim da sexta | ao começar esta | agora |
|---|---|---|---|
| `cengine` | 2,7% | 2,7% | 2,7% |
| casco | 8,5% | 9,8% | 9,2% |
| arena, dentro dela mesma | 0,0% | 0,6% | 0,6% |

| | o que se repetia | o que se fez |
|---|---|---|
| Y1 | a mistura de cor "por cima", no vidro, nas partículas e no halo | `ForgeMistura.h` (0.47.1). A terceira cópia nasceu neste ciclo, e só a ferramenta a apontou |
| Y2 | mudar o uso de uma imagem: a da sombra, a da cena e as do halo | `levarPara` (0.46.0), unido ao escrever |
| Y3 | desenhar um triângulo que cobre a tela | `criarPipelineDeTelaCheia` (0.46.0), unido ao escrever |

**O casco subiu 0,7 ponto, e não voltou.** São as passadas de imagem do halo: criar, ligar e soltar recursos
do The-Forge pede as mesmas linhas em toda ponte.

## Parecido, e fica separado

- **A mistura das pontes 2D,** no `ForgeLote.h`: ela também escreve o alfa da imagem.
- **Criar o mapa de sombra e criar a imagem da cena:** uma guarda distância e a outra, cor. Só o tamanho e a
  contagem de camadas coincidem.
- **Preencher os descritores,** na malha, na curva e no halo: cada shader tem a sua lista.

---

# Oitava revisão, ao fechar o ciclo da navegação (2026-12-29)

Sobre a `cengine` 0.29.0, a arena com o caminho da engine e o `diorama` com 17 cenas. O casco não mudou neste ciclo.

| | fim da sétima | agora |
|---|---|---|
| `cengine` | 2,7% | 2,2% |
| casco | 9,2% | 9,2% |
| arena, dentro dela mesma | 0,6% | 0,7% |

| | o que se repetia | o que se fez |
|---|---|---|
| Z1 | perguntar o caminho de tempos em tempos e seguir os pontos, na arena e na cena 17 | `Follower`, na `cengine` (0.30.0) |

**A ferramenta não apontou a Z1.** As duas cópias faziam o mesmo com nomes e ordem diferentes, e ela compara texto.
Quem achou foi a leitura das duas lado a lado. **Ao fim de cada ciclo, ler também quem usa a peça nova.**

## Parecido, e fica separado

- **Afastar os corpos,** na arena e na cena 17: na arena o jogador não cede e há quem esteja caído; na cena, quem se
  cruza se contorna. Um terceiro uso pede uma função na engine.
- **A escada de caixas,** nas cenas 12 e 17: oito linhas, com medidas de cada lugar.

---

# Nona revisão, ao fechar o ciclo da rampa (2026-12-29)

Sobre a `cengine` 0.33.1, a arena com cinco fases e o `diorama` com 18 cenas. O casco não mudou neste ciclo.

| | fim da oitava | agora |
|---|---|---|
| `cengine` | 2,2% | 2,8% |
| casco | 9,2% | 9,2% |
| arena | 0,7% dentro dela mesma | 0,6% |

| | o que se repetia | o que se fez |
|---|---|---|
| R1 | desenhar pedra por script no Blender, na cripta e na ladeira | `tools/cantaria.py`, na arena, unido ao escrever |
| R2 | ler as caixas e os pontos de uma fase de arquivo, na cripta e na ladeira | `doArquivo`, no `Fase.cpp`, unido ao escrever |
| R3 | "esta caixa está no caminho?", duas vezes no `NavMap` | uma pergunta só |

## Parecido, e fica separado

- **Guardar as duas listas de caixas, as retas e as giradas,** na arena e em duas cenas: três linhas em cada. Uma forma
  que fosse dona das listas pesaria em quem só tem uma.
- **Passar o arquivo de cena para essas listas,** na arena e na cena 17: a arena confere nomes e ordem, e a cena, não.
- **`Aabb` e `Obb` nas mesmas perguntas:** a girada chama a reta por dentro. O que se repete é a chamada.
- **A caixa reta em volta da girada,** no `NavMap`, lembra a montagem da matriz na `math3d`: são três giros iguais, com
  contas diferentes depois.

---

# Décima revisão, ao fechar o ciclo do chão que se move (2026-12-30)

Sobre a `cengine` 0.37.0, a arena com seis fases e o `diorama` com 19 cenas. O casco não mudou neste ciclo.

| | fim da nona | agora |
|---|---|---|
| `cengine` | 2,8% | 2,5% |
| casco | 9,2% | 9,2% |
| arena | 0,6% dentro dela mesma | 0,6% |

| | o que se repetia | o que se fez |
|---|---|---|
| M1 | levar todos os corpos, parar o bloco que espreme e perguntar de novo, na arena e nas cenas 17 e 19 | `carryOrStop`, na `cengine` (0.37.0) |
| M2 | as paredes altas e a moldura do portão, nos scripts da cripta, da ladeira e do fosso | `cercar_alto` e `moldura`, no `cantaria.py`, unidos ao escrever |

**A ferramenta não apontou a M1,** como na oitava revisão: cada cópia tinha outra forma. Quem achou foi ler os três usos
da peça nova lado a lado.

## Parecido, e fica separado

- **Refazer o mapa sem os blocos que estão no meio do caminho,** na arena e na cena 17: a cena tem uma ponte só, e a arena
  tem vários blocos e um mapa dividido entre partidas. Um terceiro uso pede uma função.
- **O bloco entre duas pontas,** na arena e na cena 19: num, um gatilho manda; no outro, o relógio.
