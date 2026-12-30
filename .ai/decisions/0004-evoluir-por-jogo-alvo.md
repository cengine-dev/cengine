# ADR 0004 — A engine evolui por jogo-alvo, e não por duplicação entre jogos

- **Status:** Aceito
- **Data:** 2026-12-27
- **Substitui:** o critério 2 do [ADR 0002](0002-criterio-de-promocao-anti-deposito.md)
  ("≥ 2 evidências reais"). Os critérios 1 e 3 continuam valendo.
- **Contexto de decisão:** o dono quer que o desenvolvimento se concentre na
  engine, com um salto substancial para 3D e um jogo simples ao final.

## Contexto

O ADR 0002 exigia o mesmo código escrito à mão em dois jogos antes de promovê-lo.
Isso evitou que a engine virasse depósito, e cobrou dois preços:

- a melhoria demora, porque espera um segundo jogo que pode nem vir;
- resolver um problema de engine passa a exigir a criação de um jogo.

O histórico mostra o que a regra tinha de valioso e o que não tinha:

- **Mouse (27) e arrastar (28):** o segundo consumidor usou a API sem pedir
  mudança. A espera não melhorou o desenho.
- **`SceneStack` (18):** duas das três políticas imaginadas antes do uso não
  tinham evidência, e faltava uma operação que ninguém previu. O **uso real**
  corrigiu o desenho.

O que protege a API é o uso real, e não a contagem até dois. E o `diorama` provou
que esse uso não precisa ser um jogo: um lab puxou a `camera3d` e o pipeline 3D
do casco.

## Decisão

1. **Um jogo-alvo, definido antes, limita o escopo.** Entra na engine o que ele
   precisa. "Suportar 3D" não tem fim; "suportar este jogo" tem. O jogo-alvo atual
   é a **arena**, descrita no [roteiro 3D](../roteiro-3d.md).
   (Desde 2026-12-28, a arena com tiros: [roteiro dos projéteis](../roteiro-projeteis.md).)
2. **Constrói-se antes do jogo, com prova em cena.** Cada recurso fecha com uma
   cena no `diorama` que o usa de verdade. Teste unitário sozinho não fecha
   recurso, e código sem cena não está entregue.
3. **API nova nasce experimental.** Isso fica escrito no cabeçalho e no CHANGELOG,
   e ela pode quebrar entre versões 0.x. Deixa de ser experimental quando o
   jogo-alvo a usar.
4. **`cengine` e `platform-theforge-common` são um produto só**, com um roteiro
   único e em repositórios separados. A fronteira do ADR 0001 não muda: a
   `cengine` não conhece biblioteca gráfica; o que depende de GPU ou do The-Forge
   é do casco.
5. **O `diorama` é a bancada oficial.** Recurso novo ganha uma cena lá, e não um
   jogo novo.

## O que não muda

- **Critério 1 do ADR 0002:** mecanismo puro, sem vocabulário de jogo. Vida, dano,
  inimigo e vitória são do jogo.
- **Critério 3 do ADR 0002:** o que entra na `cengine` é testável na suíte dela,
  sem janela nem GPU.
- **ADR 0003:** os jogos prontos continuam congelados.
- **Os vetos registrados.** "Agora basta um uso" não é argumento novo.
- **No casco, porta nova nasce desligada**, para não mudar os jogos que o compilam.

## Consequências

### Positivas

- A engine avança sem depender de um jogo por recurso.
- O jogo-alvo responde "isto entra?" sem discussão de gosto.

### Custos aceitos

- **Risco de API torta.** Uma cena exige menos do que um jogo. Por isso a API é
  experimental até a arena, e a etapa 6 tem de prever tempo para corrigi-la.
- **Mais quebras de API.** Consumidores fixam a `cengine` por tag e conferem a
  versão do casco.
- **Risco de depósito.** O remédio é remover: o que a arena não usar sai, ou fica
  com a razão escrita, na revisão que fecha o ciclo.

## Quando revisitar

Quando a arena estiver pronta. A revisão responde quantas APIs experimentais
mudaram ao chegar no jogo. Se foram muitas, a cena não bastou como prova, e o
jogo tem de entrar mais cedo no próximo ciclo.

## A revisão da arena (2026-12-28)

**Nenhuma API experimental mudou ao chegar no jogo.** A arena foi escrita sobre a
`cengine` 0.18.0 e o casco 0.27.0 sem pedir alteração em nenhum dos dois. A cena
bastou como prova, e a decisão continua valendo para o próximo ciclo.

A ressalva: a arena é pequena, e quem desenhou as APIs já conhecia a lista dela.

**Saiu**, porque nem a arena nem o `diorama` usavam: `collision3d::Sphere`,
`math3d::transformPoint` e `transformDirection`, e `forgeanim::finished`.

**Ficou sem a arena usar**, com a razão no cabeçalho de cada um:

| o quê | razão |
|---|---|
| `attach` e `position` | prender um objeto que troca a um corpo |
| raio contra cápsula | mirar num corpo |
| `unloadMesh` e `unloadMaterial` | sem eles, um jogo com fases acumula memória de vídeo |
| `forgeanim::setTime`, `time` e `weight` | conferir a animação contra o Blender |

As três primeiras linhas seguem experimentais. A última
é ferramenta de conferência, e não API de jogo.

## A revisão dos projéteis (2026-12-28)

**De novo, nenhuma API experimental mudou ao chegar no jogo.** Os tiros da arena
foram escritos sobre a `cengine` 0.20.0 e o casco 0.31.0, já publicados. A mesma
ressalva vale: quem desenhou as APIs conhecia a lista.

**Deixou de ser experimental:** `sweep`, luz pontual, rastro, `findJoint`,
`paraColunaMaior`. E três que tinham ficado da revisão anterior: `attach`,
`position` e o raio contra cápsula, que é a `sweep` contra um corpo por dentro.

**Continua sem uso em jogo:** só `unloadMesh` e `unloadMaterial`, pela mesma razão.

**Nada saiu.** Tudo o que o ciclo criou tem uso na arena.

**Medir antes evitou uma etapa:** desenhar em lote estava no plano. A cena 9 mostrou
4000 objetos a 0,76 ms de processador, e ele não foi escrito. O que valia a pena era
outra coisa, os 64 KB que cada objeto ocupava.

## Emenda 1 (2026-12-28): a segunda cópia

Este ADR tirou a contagem até dois, e com isso ninguém mais perguntava pelas cópias. A
[revisão de saúde](../revisao-de-saude.md) achou quatro consertos feitos duas vezes, um
em cada ponte de desenho. A pergunta que faltava é:

> **Se isto tiver um defeito, em quantos lugares eu conserto?**

1. **Ao escrever a segunda cópia, unir.** Se as duas devem ser diferentes, um comentário
   no código diz por quê. Vale para `cengine`, casco, `diorama` e jogo-alvo.
2. **Parecido não basta para unir.** Duas coisas que mudam por razões diferentes ficam
   separadas, como as duas `Aabb`.
3. **A revisão de saúde se repete ao fim de cada ciclo**, com o
   [`tools/copias.js`](../../tools/copias.js). Ele aponta; quem decide é a leitura.
4. **Vale também para o build:** `cengine.props` e `TheForgeCommon.props` são o único
   lugar que lista os `.cpp` dos dois, para os projetos novos.

## A revisão das fases (2026-12-28)

**Pela terceira vez, nenhuma API experimental mudou ao chegar no jogo.** As três fases
foram escritas sobre o casco 0.37.0, já publicado. A `cengine` não mudou neste ciclo,
como o roteiro previa.

**Deixou de ser experimental:** `PacoteDeRecursos`, que a arena usa, e o que ele chama
por dentro: `unloadMesh`, `unloadMaterial`, `unloadRig` e `unloadClip`. O
`setClearColor` também está em uso. Com isso, nada no casco é experimental.

**Nada saiu.**

**A memória não cresce:** dez voltas pelas três fases, 31 cargas, 111,4 MB da quarta à
última.

**Medir evitou uma etapa, de novo:** carregar um item por quadro, com barra de andamento.
A troca de um conjunto bem mais pesado que o da arena leva uns 20 ms, com a tela preta.

**Duas perguntas do roteiro, respondidas:**

- *Limpar o que sobra de uma fase merece uma peça do casco?* Não. Na arena, tudo o que é
  da partida mora numa estrutura só, e limpar é uma linha.
- *Escrever as fases em código incomodou?* Não com três: cada uma tem de 20 a 40 linhas.
  Ler a fase do Blender só se paga com mais fases, ou com alguém que as desenhe.

## A revisão da altura (2026-12-28)

**O `walk` deixou de ser experimental.** A arena o usou como nasceu no `diorama`, e nada
nele mudou desde a 0.24.0. **Entrou** o `stepLag`, que faltava ao lado dele. **Nada saiu:** o
`slide` ainda tem quem precise dele ([task 40](../task/40-revisao-da-altura.md)).

**O casco não mudou neste ciclo**, como a `cengine` não mudou no das fases.

**Uma amostra grande achou o que a suíte não via.** Na etapa 4, os testes passavam, e 8 de
600 partidas de robô tinham inimigos presos perto da escada. O robô agora mora na arena, em
`tools/robo.cpp`.

## A revisão do cenário (2026-12-29)

**Deixaram de ser experimentais** o `scene3d` e, no casco, a `CenaDeArquivo`. A arena usou os
dois como nasceram. Nada na `cengine` nem no casco é experimental hoje. **Nada saiu.**

**O defeito do ciclo estava no log, e ninguém o leu.** Os arqueiros saíram brancos porque o
limite de materiais estourou. O log dizia isso; na tela, pareciam fantasmas de propósito, e
quem jogou perguntou se era. Os testes e o robô não desenham, e não tinham como ver. O casco
agora conta o que não carregou, e a arena escreve o número na tela.

**Quem confere precisa saber o que procurar.** A colisão contra a pedra se confere no script,
antes de gravar, porque é ali que se sabe das duas coisas. Foi assim também com a tangente que
faltava (task 22 do casco, aberta desde o começo do 3D): quem recusa é o exportador.

**Em aberto:** na cripta, um quadro isolado levou 160 ms numa partida e 86 ms em outra; a
média é a da tela, 16,7 ms. O registro agora diz em que quadro foi e quantos passaram de
25 ms.

## A revisão do som (2026-12-29)

**Deixaram de ser experimentais** a `audio3d` e, no casco, o som que se repete. Nada na
`cengine` nem no casco é experimental hoje. **Nada saiu.**

**Pela primeira vez, uma API experimental mudou ao chegar no jogo.** O campo `near` é também uma
macro do `windows.h`. Passou nos testes, no VS2019 e no `diorama`, que não o usava; a arena não
compilou. É para isso que existe o estágio experimental, e agora um teste liga a macro.

**Duas vezes o efeito estava certo na conta e não se percebia.** A luta soava igual com alcances
folgados, e a música da cripta sumia porque a caixa do monitor não toca graves. A medida dizia se tudo
*tocava*; faltava medir se a diferença *se ouvia*, na caixa de quem joga. Quem disse foi o dono,
as duas vezes.

**A pergunta do roteiro**, se a porta de áudio e a `audio3d` viram uma só: não
([task 44](../task/44-revisao-do-som.md)).

**Em aberto:** trocar de fone com o jogo aberto nunca foi testado.

## A revisão das camadas (2026-12-29)

**Deixaram de ser experimentais**, no casco, a camada de animação e o `PassoDoCorpo`. Nada na `cengine`
nem no casco é experimental hoje. **Nada saiu**, e a `cengine` não mudou neste ciclo.

**O recurso novo era quase todo do The-Forge,** que já misturava com um peso por osso. O que faltava
era a conta de quanto cada animação pesa e de para onde vão as pernas. Ela tem testes sem janela.

**Separar a regra do desenho rendeu.** Na etapa 3 o jogo ficou idêntico, bit a bit, com o número em
zero, e o robô mediu a mudança antes de ela aparecer na tela.

**O robô mede, e quem decide é o dono.** Ele vence perto do dobro golpeando andando. Diminuir a
velocidade não devolvia a dificuldade, e a primeira ideia do roteiro era essa. O dono jogou e
manteve como está.

## A revisão da luz e cor (2026-12-29)

**Deixaram de ser experimentais**, no casco, a luz sem corte, o halo e a ambiente de duas cores. O
`setTone` continua: nenhum jogo mudou o padrão dele. **Nada saiu**, e a `cengine` não mudou.

**Medir antes de fazer rendeu.** O maior risco do roteiro era pesar demais na placa integrada. O tempo dela
passou a ser medido na primeira etapa, e o ciclo inteiro custou cerca de 0,8 ms dos 16,7.

**O teste do dono também se confere.** Na etapa 2, o registro mostrou que a versão nova ainda não tinha sido
aberta. Desde então, antes de publicar, o horário do registro se compara com o do programa.

**Cada ferramenta ganha uma ficha de uso** no fim do ciclo em que nasce, na pasta `docs` do repositório
dela. A primeira é a da luz e cor.

## A revisão da navegação (2026-12-29)

**Deixou de ser experimental** a `navigation3d`, que ganhou o `Follower` na revisão. **O veto ao caminho na engine
saiu,** e o código de caminho da arena também: de 228 para 42 linhas.

**Um defeito antigo tinha causa numa conta refeita.** A arena calculava com cantos quadrados o que a colisão faz com
corpo redondo. Por isso o mapa novo não refaz nenhuma conta: ele pergunta ao `walk`.

**Testar um de cada vez escondeu o defeito do grupo.** Todo teste passava com um perseguidor. Com vinte eles se
travavam e caíam, e quem viu foi o dono. O que se usa em grupo se testa em grupo.

**A régua do robô não bastou, e serviu.** Duas fases saíram dos 3 pontos. Trocar uma peça de cada vez mostrou que na
muralha eram os arqueiros, que enxergam antes, e que na cripta boa parte era o próprio robô. O dono jogou e manteve.

## A revisão da rampa (2026-12-29)

**Deixaram de ser experimentais** o bloco girado, o `Solids`, a rampa do `walk` e a do mapa, e a linha `block` do
arquivo de cena. **Nada saiu.** Na `cengine` nada mais é experimental, e no casco só o `setTone`.

**Quem não usa não paga nem muda.** Foi a regra do ciclo: caixa reta seguiu pelo caminho antigo, e as quatro fases da
arena saíram idênticas em toda etapa. Um defeito antigo do `walk` só existia com bloco girado por perto.

**Um teste novo precisa falhar no código velho.** Um deles passou duas vezes sem pegar o defeito que descrevia. Desde
então, antes de confiar num teste, ele roda contra a versão com o defeito.

**O que se vai testar aparece primeiro.** O dono procurou a rampa e não a achou, porque ela estava atrás de uma tecla.
As portas do pátio nasceram do mesmo pedido, e foram ideia do dono.

## A revisão do chão que se move (2026-12-30)

**Deixaram de ser experimentais** o `carry` e o `NavMap::refresh`. **Entrou o `carryOrStop`,** que nasceu do uso: três
lugares escreveram o mesmo laço em volta do `carry`. **O casco não mudou,** como previsto, e só o `setTone` segue
experimental.

**O que se move ficou fora do `walk`.** É uma pergunta a mais, feita antes dele. Quem não tem bloco que anda não paga nada,
e as cinco fases antigas saíram idênticas.

**A régua do pedaço de mapa é o mapa inteiro.** Refazer um pedaço tem de dar o mesmo que montar do zero, lugar por lugar.
Com uma régua dessas, três defeitos plantados de propósito foram pegos na hora.

**Quem usa mostra o que falta.** Sozinho, o `carry` parecia pronto. Foi o segundo e o terceiro uso que mostraram o laço
repetido.
