# Roteiro das fases

- **Escrito em:** 2026-12-28
- **Estado:** **fechado em 2026-12-28** (casco 0.38.0)
- **Regra que o governa:** [ADR 0004](decisions/0004-evoluir-por-jogo-alvo.md), com a Emenda 1
- **Vale para:** `cengine`, `platform-theforge-common` (o casco), `diorama` e `arena`
- **Vem depois do:** [plano de saúde](plano-de-saude.md), fechado

## O jogo-alvo: a arena, agora com três fases

| fase | cenário | o que só ela tem | o que ela cobra da engine |
|---|---|---|---|
| 1. O pátio | o de hoje, com chão de textura | nada: é a régua | trocar sem mudar o que já funciona |
| 2. A cripta | escura e apertada | tochas, e quase nenhuma luz do céu | luz e cor de fundo de cada fase |
| 3. A muralha | comprida, maior que a tela | o **gigante**, um inimigo novo | soltar e carregar modelo, esqueleto e animação |

Derrubados todos, um portão se abre. Atravessá-lo escurece a tela e começa a fase
seguinte.

**É o suficiente quando tiver:**

- as três fases, jogadas do começo ao fim sem voltar ao título;
- derrota que recomeça **a fase**, e vitória depois da terceira;
- nenhuma travada visível na troca;
- memória da placa de vídeo igual depois de dez voltas pelas três;
- nada de uma fase sobrando na outra: tiro, luz, partícula, rastro ou som.

**Não terá:** save, escolha de fase, altura ou escada, duas fases carregadas ao mesmo
tempo, mapa que carrega enquanto se anda, editor. Pedido fora desta lista vai para
depois.

## O que é da engine e o que é do jogo

Quantas fases, o que há em cada uma, quando o portão abre e o que se guarda de uma para
outra são da arena. A engine entrega o que está por baixo: carregar um conjunto,
soltá-lo inteiro e trocar sem travar.

**A `cengine` talvez não mude neste ciclo.** O que falta está quase todo no casco, e
código sem necessidade não entra só para ela ganhar versão.

## De onde partimos (`cengine` 0.22.0, casco 0.34.0)

| | situação |
|---|---|
| soltar malha e material | pronto e visto na cena 4; nenhum jogo usa |
| soltar esqueleto e animação | **não existe**. Cabem 8 esqueletos e 64 animações até o programa fechar; o `diorama` já gasta 5 dos 8 |
| soltar uma fase inteira | **um por um, à mão**. Esquecer um não dá erro: a memória só cresce |
| cor de fundo | só na abertura do programa |
| luz, ambiente e sombra | já mudam a cada quadro |
| escurecer a tela | há o retângulo cheio com transparência; falta ver se ele cobre os textos |
| quadro demorado | a engine já limita o tempo que passa para o jogo |
| cenário da arena | escrito dentro da `Partida`: paredes, obstáculos, portões e quantidades |

**A carga é rápida hoje.** No registro da última partida, os 4 modelos, 10 materiais e
10 animações entram no mesmo segundo em que o programa abre. O registro não marca menos
que isso, então a etapa 3 mede antes de construir qualquer coisa.

## As etapas

| # | etapa | onde | fecha quando |
|---|---|---|---|
| 1 | Soltar animação (**feita**, casco 0.35.0) | casco | esqueleto e animação vão e voltam sem parar (cena 4) |
| 2 | O pacote (**feita**, casco 0.36.0) | casco | um conjunto inteiro sai com uma chamada (cena 4) |
| 3 | A troca (**feita**, casco 0.37.0: coube numa chamada só) | casco | dois cenários se trocam sem travada visível (cena 11, nova) |
| 4 | A fase como dado (**feita**) | `arena` | o jogo de hoje, igual, com o cenário vindo de fora |
| 5 | As três fases (**feita**) | `arena` | a lista do jogo-alvo está cumprida |
| 6 | Revisão (**feita**, casco 0.38.0) | todos | API experimental decidida, revisão de saúde repetida |

Cada etapa é uma versão, e a seguinte só começa depois de conferida na tela.

### 1. Soltar animação

`unloadRig` e `unloadClip`, com os mesmos handles de malha e material: o antigo deixa de
valer, e não passa a apontar para outro.

A diferença é que um boneco **usa** o esqueleto e as animações enquanto existe. Soltar um
que está em uso é recusado, com aviso no registro. Destruir o boneco junto esconderia o
erro de quem chamou.

**De passagem:** o registro escreve `[FALTOU]` em todo material sem textura, mesmo quando
ninguém pediu uma. O aviso que vale se perde no meio.

### 2. O pacote

Um dono para tudo o que se carrega junto. O jogo carrega **por ele**, recebe os mesmos
handles de hoje, e ele solta tudo de uma vez.

    PacoteDeRecursos cripta;
    m_chao = cripta.malha("cripta.bin");
    ...
    cripta.soltar();

- O que vale para o jogo todo (o guerreiro, os sons) fica num pacote que nunca é solto.
- Quem carrega direto, sem pacote, continua como está.
- Ele solta na ordem certa: bonecos, depois animações e esqueletos.

### 3. A troca

**Medir primeiro**, com um conjunto bem mais pesado que o da arena: quanto tempo o quadro
da troca leva, e quanto de memória há no pior momento.

- Se couber no escurecer da tela, a troca é uma chamada só, e acabou.
- Se não couber, o pacote passa a carregar um item por quadro, com o andamento para uma
  barra.

Entra também a **cor de fundo por quadro**. E uma decisão com preço: soltar a fase antiga
**antes** de carregar a nova gasta menos memória, e as vagas só voltam dois quadros
depois. Com a tela escura, esperar esses quadros não custa nada.

As teclas 0 a 9 do `diorama` acabaram: a cena 11 precisa de outra forma de chegar a ela.

### 4. A fase como dado

A `Partida` passa a receber a fase: paredes, obstáculos, portões, onde o jogador nasce,
quem entra e em que ordem. **Só mover:** a fase 1 é o cenário de hoje, e os testes atuais
passam sem mudar o que esperam.

### 5. As três fases

Provavelmente em duas partes: primeiro o fluxo (portão, escurecer, recomeçar a fase) com
o pátio e a cripta, e depois a muralha com o gigante.

A muralha é maior que a tela: a câmera e a área de sombra passam a seguir o jogador de
verdade. As duas já aceitam isso; falta ver se a borda da sombra aparece.

### 6. Revisão

A de sempre (ADR 0004): `unloadMesh`, `unloadMaterial` e o que nasceu aqui deixam de ser
experimentais ou saem. E a de saúde, com o `tools/copias.js`. O retrato do ecossistema
se atualiza.

## O que pode dar errado

- **O pacote virar um "gerente de recursos".** Ele não procura por nome, não conta quem
  usa e não divide recurso entre fases. Se a arena pedir isso, é outra conversa.
- **Medir com cena leve demais.** A arena tem 123 KB de modelos: qualquer troca parece
  rápida com ela. Por isso o conjunto pesado na etapa 3.
- **Sobra de uma fase na outra.** A arena já tem este cuidado entre partidas, feito à mão
  em cinco lugares. A etapa 5 diz se isso merece uma peça só.

## Decidido pelo dono (2026-12-28)

1. **As três fases são estas**, com o gigante só na muralha.
2. **A vida volta cheia a cada fase**, e perder recomeça só a fase.
3. **O cenário se escreve em código neste ciclo.** Se três fases à mão incomodarem, ler a
   fase do Blender é candidato ao ciclo seguinte.

## O que ficou pronto (2026-12-28)

| critério | resultado |
|---|---|
| as três fases sem voltar ao título | sim |
| derrota recomeça a fase, vitória depois da terceira | sim, com teste automático |
| nenhuma travada visível na troca | nenhuma vista; uns 20 ms, com a tela preta (cena 11) |
| memória igual depois de dez voltas | 111,4 MB da 4ª à 31ª carga |
| nada de uma fase sobrando na outra | nada visto; o que é da partida mora numa estrutura só |

A `cengine` não mudou, como previsto. O que se aprendeu está na
[revisão das fases](decisions/0004-evoluir-por-jogo-alvo.md) e na
[segunda revisão de saúde](revisao-de-saude.md).
