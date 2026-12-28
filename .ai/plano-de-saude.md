# Plano de saúde do código — cengine e casco

- **Escrito em:** 2026-12-28, a partir da [revisão de saúde](revisao-de-saude.md)
- **Estado:** **fechado em 2026-12-28**. Etapa 1 feita (`cengine` 0.21.0); etapa 2 feita (casco 0.31.2); etapa 3 feita
  (casco 0.32.0); etapa 4 feita (casco 0.33.0); etapa 5
  feita (casco 0.34.0); etapa 6 feita (`cengine` 0.22.0)
- **Decidido:** a parte 3D do casco passa a usar o `Vec3` da engine; a ordem das
  etapas é a do relatório

## A restrição que manda no plano

Treze projetos antigos (12 jogos e o `vigil`) compilam os `.cpp` do casco direto da
pasta irmã, com uma lista feita à mão, sem o `.props` e sem a `math3d`. Nenhum deles
usa malha, esqueleto ou animação. Eles não são tocados, e têm de continuar compilando.
Então:

1. **arquivo novo no casco é cabeçalho**, nunca `.cpp`;
2. **nada que eles incluem pode pedir a `math3d`.** Hoje o `TheForgeWindowManager`
   inclui o `ForgeMesh.h` para todo mundo; a etapa 4 resolve isso antes de trocar o
   vetor.

**Como conferir sem compilar os jogos:** compilar os quatro `.cpp` de desenho e janela
do casco, fora de qualquer projeto, com as pastas de inclusão que esses jogos têm.
É o `test/projeto-antigo.ps1` do casco, e roda em toda etapa que mexe nele.

## Regras de todas as etapas

- Uma etapa por vez, cada uma com a sua versão. A seguinte só começa com a anterior
  conferida por você.
- São reformas: **a tela tem de ficar igual**. As exceções estão escritas na etapa.
- Antes de pedir o seu teste: as suítes da `cengine`, do `diorama` e da arena, e a
  compilação Release dos dois executáveis.
- Commit, push e tag só com o seu aval.

## As etapas

| # | etapa | itens | onde | o que você testa |
|---|---|---|---|---|
| 1 | Várias formas numa pergunta só | S3, inversa | `cengine`, `diorama`, arena | tiros e mira |
| 2 | O casco com testes próprios | O2 | casco, `diorama` | nada |
| 3 | Um lote só para as pontes 2D | S1, D1, HUD | casco, `diorama`, arena | cena nova de HUD, arena |
| 4 | O `Vec3` no casco | S2 | casco, `diorama`, arena | luz, sombra, partículas |
| 5 | A malha por dentro | S5, S6, O1 | casco, `diorama` | todas as cenas |
| 6 | A engine se descreve | S4 | `cengine`, `diorama`, arena | abrir os dois |

### 1. Várias formas numa pergunta só

**Muda:**

- `raycast` e `sweep` ganham uma versão que recebe uma lista de caixas
  (`std::span<const Aabb>`), como o `slide`, e devolvem o toque mais próximo;
- **regra do empate: vale a primeira da lista.** Fica escrita no cabeçalho e testada;
- os sete laços de fora passam a usá-la: dois na arena e cinco no `diorama`;
- a inversa 4x4 sai da `camera3d` para a `math3d`, com teste próprio;
- o CMake liga `-Wall -Wextra` ao compilar a própria engine, e os
  avisos que aparecerem são resolvidos.

**Não muda:** o laço dos lutadores na arena. Ele precisa saber quem foi atingido e
quem ignorar, e isso é regra do jogo.

**Fecha quando:** os testes cobrem lista vazia, empate, a mais próxima no fim da lista
e uma comparação com o laço escrito à mão, em casos sorteados com semente fixa.

**Você testa:** cenas 3, 6 e 8 do `diorama` e uma partida na arena, atirando colado na
parede e numa quina.

### 2. O casco com testes próprios

**Muda:**

- as cinco suítes do casco que moram no `diorama` vão para `test/` no casco;
- o CMake fica **dentro de `test/`**, e não na raiz: na raiz, o `diorama` e a arena
  passariam a compilá-lo ao baixar o casco;
- CI no GitHub, em Linux e Windows;
- entra o script de compatibilidade com os projetos antigos.

**Limite:** o CI só cobre a parte que não depende do The-Forge. O script, a compilação
dos executáveis e a tela continuam sendo conferidos nesta máquina.

**Fecha quando:** a soma dos testes do casco e do `diorama` é a de antes, o CI passa e o
script passa contra o casco de hoje.

### 3. Um lote só para as pontes 2D

**Muda:**

- nasce um cabeçalho interno, o lote de vértices do quadro: buffer por quadro,
  contagem, teto, aviso único e descarte. `ForgeLineUi` e `ForgeSpriteUi` ficam com o
  vértice e o pipeline. Os nomes e as assinaturas públicas não mudam;
- a conta de teto e descarte fica separada da placa de vídeo, para ser testada no CI;
- o `ForgeBillboard.h` usa a mesma peça **se couber sem adaptador**. Se não couber, o
  motivo fica anotado no código;
- **D1:** sem o atlas, os sprites são desligados com um erro no log, e o jogo continua;
- `forgeline::drawRect`, para o retângulo que a arena monta com dois triângulos.

**Cena nova no `diorama`:** a 10, HUD, com barras, linhas, sprites e texto. Hoje nem o
`diorama` nem a arena desenham sprites, então a mudança ficaria sem prova na tela.

**Você testa:** a cena 10; a mesma cena com o arquivo do atlas renomeado (tem de abrir
sem os sprites); e as barras de vida da arena.

### 4. O `Vec3` no casco

Em duas partes, nesta ordem:

1. **O 3D vira opcional.** Uma propriedade `TheForgeCommon3D` no `.props`, igual à que
   já existe para o esqueleto. Sem ela, o casco não compila o `ForgeMesh.h`. A
   configuração da janela continua num cabeçalho sem `Vec3`. É o que protege os
   projetos antigos.
2. **A troca.** Posição, direção e centro passam de `float[3]` para `math3d::Vec3` em
   luz, sombra, billboard e partículas. A conta escrita à mão passa a usar a `math3d`,
   e a função `copiar` some da arena e do `diorama`.

**Não muda:** cor continua `float[3]`, porque não é posição nem direção. O `vec3` do
The-Forge continua por dentro, onde se fala com a placa.

**Quebra a API 3D**, só para a arena e o `diorama`, que mudam junto. A propriedade
esquecida tem de dar um erro que diga o nome dela.

**Fecha quando:** os testes de luz, sombra e partículas passam com os mesmos valores
esperados, e o script de compatibilidade passa.

**Você testa:** sombra, luz pontual, explosão e rastro no `diorama`, e uma partida.

### 5. A malha por dentro

**Muda:**

- **S5:** o que vem depois da pose nos shaders vai para um `.h.fsl` só, no par da malha
  e no da sombra;
- **S6:** o `forgeskeleton` recebe o esqueleto que o `forgeanim` já carregou, em vez do
  arquivo. Quebra só a cena da malha do `diorama`;
- **O1:** o `ForgeMesh.h` se divide em cabeçalhos por assunto (recursos, pipelines,
  sombra, fila). Quem usa continua incluindo só ele. Primeiro mover sem alterar nada,
  num commit; depois quebrar o `load` de 260 linhas, em outro;
- de passagem: `enterOverlay` com `returnToScene`, "vaga mais geração" e um atalho para
  o material de cor simples.

**Fecha quando:** nenhum shader ou função aparece em dobro no detector, sem contar o
que ficou anotado como diferente de propósito.

**Você testa:** todas as cenas, com atenção ao boneco animado e à sombra dele, e uma
partida.

### 6. A engine se descreve

**Muda:** nasce o `cengine.props`, no molde do casco: cada módulo se liga por uma
propriedade e traz os `.cpp` e a pasta de inclusão. A arena e o `diorama` trocam a
lista à mão por ele. A task 30 ganha a nota: continua fechada para os jogos antigos e
vale para os projetos novos.

**Fecha quando:** os dois compilam sem citar nenhum `.cpp` da engine, e um `.cpp` de
teste, posto e retirado, entra sem editar nenhum dos dois.

**Você testa:** abrir o `diorama` e a arena.

## Ao fechar

**Feito em 2026-12-28.** O antes e depois está no fim da
[revisão](revisao-de-saude.md), e a regra é a Emenda 1 do
[ADR 0004](decisions/0004-evoluir-por-jogo-alvo.md).

- Rodar o detector de novo e comparar com o relatório. Ele vai para o repositório, para
  servir na próxima vez.
- Emendar o ADR 0004 com a regra: ao escrever a segunda cópia, unir ou anotar por que
  são diferentes. A revisão se repete ao fim de cada ciclo.
- Atualizar o retrato do ecossistema, que ainda não fala da arena nem do 3D.
- Depois disso, o próximo tema: **fases**.

## Fora deste plano

- A task 21 do casco (os globais): é a maior reforma, e nada aqui depende dela.
- As tasks 31 e 32 da `cengine`, e as 19, 22 e 23 do casco.
- O3, O4 e O5, fora os avisos da etapa 1: resolver ao passar pelo arquivo.
- O áudio, as ferramentas e o resto do `ForgeUi` e da janela, que a revisão não leu.
