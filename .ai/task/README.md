# Plano de Melhoria — CEngine

Este diretório contém o plano de melhoria da engine, derivado de uma avaliação
técnica (arquitetura + boas práticas). Cada arquivo é uma tarefa independente,
numerada na **ordem de desenvolvimento recomendada**.

## Princípio da ordenação

A mudança de maior impacto é **tirar o roteamento do core** e reorganizar em
módulos (`cengine::core` + `cengine::routing`, ver [ADR 0001](../decisions/0001-modular-core-vs-modules.md)).
Como é grande e *breaking*, ela é feita cedo — porém **precedida de uma rede de
segurança barata** e **separando "mover" de "redesenhar"**.

**Ordem de execução recomendada** (não é estritamente a ordem numérica):

1. **Rede de segurança (01):** adicionar `override` — trivial e endurece o
   compilador **antes** da grande movimentação de código.
2. **Reorganização estrutural (05a):** mover para `core/` + `modules/routing/`,
   CMake multi-target, namespaces por camada. **Move puro, sem mudar
   comportamento** (absorve a antiga tarefa 03 de namespace).
3. **Redesenho do roteador (05b):** enxugar o `IRouter`, unificar Scene/Screen,
   desacoplar — já isolado dentro de `cengine::routing`.
4. **Correções de qualidade (02, 04, 06):** nomes invertidos, `const`/logging e
   ciclo de vida das cenas — agora no lugar final.
5. **Ecossistema/build (07–08):** padrão C++, presets, CI.
6. **Limpeza final e documentação (09–11).**
7. **Ciclo 0.2.0 — design de API (12 → 13):** primeiro tirar a contabilidade
   de `onEnter` da `IScene` (12, cirurgia pequena), depois separar Router
   (máquina de estados) de Repository (provedor de cenas) (13). As duas são
   *breaking* — agrupar no bump 0.2.0. ✅ (release 0.2.0 publicado)
8. **Ciclo 0.3.0 — tempo no loop (14):** `update(dt)` com fixed timestep no
   `EngineManager` — a última lacuna estrutural do core e o pré-requisito do
   futuro `cengine::physics` (ADR 0001). *Breaking* nas portas
   `IGameManager`/`IScene` — âncora do bump 0.3.0. ✅ (release 0.3.0 publicado)
9. **Ciclo 0.4.0 — modo hospedado (15):** `frame(dt)` para hosts com inversão
   de controle (The-Forge). Desenho validado pela fase 1 da PoC The-Forge no
   8Puzzle; adaptador `8PuzzleForge` migrado. ✅ (release 0.4.0 publicado)
10. **Ciclo 0.5.0 — fim do quadro na janela (16):** `IWindowManager::present()`
    para o modo próprio fechar/apresentar o quadro depois do `render()` —
    pré-requisito da fase 2 da PoC The-Forge (task 02 do 8Puzzle, modo
    biblioteca). *Breaking* pequeno na interface — âncora do bump 0.5.0.
    ✅ (release 0.5.0 publicado; validado pelo degrau 2 da fase 2 —
    `TheForgeWindowManager` com o quadro de GPU no par `update()`/`present()`)
11. **Ciclo 0.6.0 — janela obrigatória (21) + FlowRouter de carona (19):**
    remover a hipótese do `nullptr` no `EngineManager` (*breaking*, âncora
    do bump — saiu pela **opção B**: factories `owned()`/`hosted()`) e
    extrair a mecânica da fachada de navegação (`FlowRouter<TFlow>`,
    opt-in) na mesma visita. O aceite mudou em relação ao proposto:
    **8puzzle e spaceinvaders foram estacionados na 0.5.0 como documentação
    viva (ADR 0003)** — quem valida o novo desenho é a suíte da cengine e o
    asteroids, que nasce como terceiro consumidor. A task 20 segue
    **estacionada** (gate não disparou — ver ADR 0002).
    ✅ (release 0.6.0 publicado; suíte 49/49 verde)

> Regra prática: manter a suíte de testes **verde a cada tarefa**. Nenhuma
> tarefa deve ser mergeada com testes quebrados.
>
> **Nota sobre a tarefa 03:** o namespace deixou de ser tarefa isolada — ele
> nasce junto da reorganização em módulos (05a), como `cengine::core` /
> `cengine::routing`. O arquivo 03 permanece como referência técnica.

## Decisões de arquitetura (ADRs)

O plano é guiado por decisões registradas em [`../decisions/`](../decisions/).
Ler antes de executar as tarefas de arquitetura:

- [ADR 0001 — Core mínimo (loop) + módulos opcionais](../decisions/0001-modular-core-vs-modules.md):
  o core é só o game loop + portas; roteamento e física são módulos opt-in no
  mesmo repo. Reformula a tarefa 05 (dividida em 05a/05b) e absorve a 03.
- [ADR 0002 — Critério de promoção (filtro anti-depósito)](../decisions/0002-criterio-de-promocao-anti-deposito.md):
  código só entra na engine se for mecanismo puro (sem vocabulário de jogo),
  com ≥ 2 **evidências reais** de necessidade e testável na própria cengine.
  Governa as tarefas 17–21 e toda promoção futura.
  **Emenda 1 (2026-07-14):** um jogo estacionado continua valendo como
  evidência — congelar suspende a manutenção, não o aprendizado. O pedágio é
  que a suíte da engine precisa **encarnar o caso de uso do jogo congelado**
  (foi o que destravou a tarefa 17).
- [ADR 0003 — Consumidores estacionados como documentação viva](../decisions/0003-consumidores-estacionados-documentacao-viva.md):
  8puzzle e spaceinvaders ficam pinados na cengine 0.5.0 e saem dos
  critérios de aceite; o asteroids é o consumidor de validação do 0.6.0 em
  diante.
- [ADR 0004 — Evoluir por jogo-alvo](../decisions/0004-evoluir-por-jogo-alvo.md):
  **substitui o critério 2 do ADR 0002.** Entra na engine o que o jogo-alvo
  precisa, provado por uma cena no `diorama`; a API nasce experimental. A ordem
  do trabalho está no [roteiro 3D](../roteiro-3d.md).

## Índice

| # | Tarefa | Prioridade | Categoria |
|---|--------|------------|-----------|
| 01 | [Adicionar `override` em todas as sobrescritas](01-add-override.md) | 🔴 Alta | Boas práticas |
| 02 | [Corrigir nomes invertidos (`shouldExit`, `isNextState…`)](02-fix-inverted-names.md) | 🔴 Alta | Boas práticas |
| 03 | [Introduzir namespaces](03-namespace.md) *(absorvida pela 05a)* | 🟡 Média | Arquitetura |
| 04 | [`const`-correctness + remover logging da lib](04-const-and-logging.md) | 🟡 Média | Boas práticas |
| 05a | [Reorganização estrutural: `core` + `routing`](05a-restructure-modules.md) | 🔴 Alta (arq.) | Arquitetura |
| 05b | [Redesenhar o `IRouter`](05b-redesign-irouter.md) | 🔴 Alta (arq.) | Arquitetura |
| 06 | [Corrigir ciclo de vida / referências de cena](06-scene-lifetime.md) | 🟡 Média | Arquitetura |
| 07 | [Alinhar padrão C++ entre cengine e consumidores](07-cpp-standard.md) | 🟡 Média | Ecossistema |
| 08 | [Presets portáveis + CI (Debug + sanitizers)](08-presets-and-ci.md) | 🟢 Baixa | Ecossistema |
| 09 | [Higiene de código (includes, código morto)](09-code-hygiene.md) | 🟢 Baixa | Boas práticas |
| 10 | [Eliminar magic string e estados *stringly-typed*](10-typed-states.md) | 🟢 Baixa | Boas práticas |
| 11 | [Documentação (Doxygen + uso no README)](11-documentation.md) | 🟢 Baixa | Documentação |
| 12 | [Tirar a contabilidade de ativação (`onEnter`) da `IScene`](12-scene-activation-bookkeeping.md) | 🟡 Média | Arquitetura |
| 13 | [Separar responsabilidades: Router × Repository](13-router-repository-responsibilities.md) | 🔴 Alta (arq.) | Arquitetura |
| 14 | [Tempo no loop: `update(dt)` separado de `render()`](14-time-in-the-loop.md) | 🔴 Alta (arq.) | Arquitetura |
| 15 | [Modo hospedado: dirigir o loop de fora (`frame(dt)`)](15-hosted-loop-mode.md) | 🟡 Média | Arquitetura |
| 16 | [Fim do quadro na janela: `IWindowManager::present()`](16-window-present-hook.md) | 🟡 Média | Arquitetura |
| 17 | [Colisão 2D: detecção opt-in (AABB + círculo)](17-collision2d-detection.md) ✅ 0.7.0 | 🟡 Média | Arquitetura |
| 18 | [Scene stack e overlays](18-scene-stack-overlays.md) ✅ 0.11.0 | 🟡 Média (extraída do Delve, validada pelo Bulwark) | Arquitetura |
| 19 | [FlowRouter: extrair a mecânica da fachada de navegação](19-flow-router-facade.md) ✅ 0.6.0 | 🟢 Baixa (carona) | Arquitetura |
| 20 | [Vocabulário de input como porta](20-input-vocabulary-port.md) ✅ 0.8.0 | 🟡 Média | Arquitetura |
| 21 | [`IWindowManager` obrigatório: remover a hipótese do `nullptr`](21-window-manager-mandatory.md) ✅ 0.6.0 | 🟡 Média (breaking, 0.6.0) | Arquitetura |
| 22 | [Colisão 2D: resolução (recorte a decidir)](22-collision2d-resolution.md) | 🟢 Baixa/Média (2/2 para eixo-separado: mario + zelda; 0 consumidores de penetração/MTV — comparar antes de promover) | Arquitetura |
| 23 | [Câmera / viewport (mundo→tela + culling)](23-camera-viewport.md) | ✅ done (0.10.0 — `cengine::camera2d`: transformada+culling; seguimento ficou nos jogos; zelda valida, mario pinado 0.9.0) | Arquitetura |
| 24 | [Áudio como porta (`play(id)`), backend na plataforma](24-audio-port.md) ✅ 0.9.0 | 🟡 Média (gate disparou com 2/2: breakout + mario@0fab493; mario valida a 0.9.0) | Arquitetura |
| 25 | [Clip de animação de sprite (frames sobre tempo)](25-sprite-animation-clip.md) | ✅ done (0.10.0 — `cengine::anim`: máquina clip+frame+acumulador; seleção/vocabulário ficam nos jogos; zelda valida, mario pinado 0.9.0; spaceinvaders segue sem linkar — opt-in) | Arquitetura |
| 26 | [Grade em pixels: célula ↔ pixel](26-grid-pixel-mapping.md) ✅ 0.14.0 | 🟢 Baixa/Média (gate disparou quando a VOLTA chegou a 2: bulwark + tactics; delve é a 3ª evidência da ida) | Arquitetura |
| 27 | [Mouse como porta de input](27-mouse-vocabulary-port.md) ✅ 0.14.0 | 🟡 Média (2/2 — e o 2º consumidor usou a forma do 1º SEM MUDAR NADA, que é o sinal mais forte deste filtro) | Arquitetura |
| 28 | [Arrastar na porta de ponteiro](28-drag-vocabulary-port.md) ✅ 0.15.0 | 🟡 Média (2/2 — o MESMO sinal outra vez: as duas leituras, os quatro campos, zero pedidos de mudança) | Arquitetura |
| 29 | [`camera3d`: a metade de MUNDO em tres eixos](29-camera3d.md) ✅ 0.16.0 | 🟡 Média (2/2 — vigil escreveu à mão, diorama extraiu; 15 testes, 4 deles o pedágio da Emenda 1) | Arquitetura |
| 30 | [A cengine se publica para UM consumidor só (e tem dois)](30-dependencia-partida.md) | ✅ **fechada em NEGATIVO** (2026-09-13): os 12 jogos não serão tocados, então o defeito não tem evento que o exponha. O padrão que sobrou está em uso no `diorama` | Build |
| 31 | [`collision2d`: a borda responde de dois jeitos](31-collision2d-a-borda.md) | 🟡 **ABERTA — proposta escrita** | Arquitetura |
| 32 | [O vocabulário das portas](32-vocabulario-das-portas.md) | 🟡 **ABERTA — proposta escrita** (cobre 2.5 e 2.11; a 1.4 foi para o casco 0.26.0) | Arquitetura |
| 33 | [`math3d`: a pose de um objeto no mundo](33-math3d-e-a-pose-no-mundo.md) | **done** (0.18.0) | Mecanismo 3D |
| 34 | [`collision3d`: formas, raio e deslize](34-collision3d.md) | **done** (0.18.0) | Mecanismo 3D |
| 35 | [`sweep`: a colisão de quem anda rápido](35-sweep.md) | **done** (0.20.0) | Mecanismo 3D |
| 36 | [Várias formas numa pergunta só](36-varias-formas-numa-pergunta.md) | **done** (0.21.0) | Saúde do código |
| 37 | [A engine se descreve](37-a-engine-se-descreve.md) | **done** (0.22.0) | Saúde do código |
| 38 | [`walk`: chão e queda](38-walk.md) | **done** (0.23.0) | Mecanismo 3D |
| 39 | [`walk`: escada](39-walk-escada.md) | **done** (0.24.0) | Mecanismo 3D |
| 40 | [Revisão do ciclo da altura](40-revisao-da-altura.md) | **done** (0.25.0) | Mecanismo 3D |
| 41 | [O arquivo de cena](41-o-arquivo-de-cena.md) | **done** (0.26.0) | Mecanismo 3D |
| 42 | [Revisão do ciclo do cenário](42-revisao-do-cenario.md) | **done** (0.26.1) | Mecanismo 3D |
| 43 | [De onde vem o som](43-de-onde-vem-o-som.md) | **done** (0.27.2) | Mecanismo 3D |
| 44 | [Revisão do ciclo do som](44-revisao-do-som.md) | **done** (0.27.2) | Mecanismo 3D |
| 45 | [Revisão do ciclo das camadas](45-revisao-das-camadas.md) | **done** (casco 0.44.1) | Mecanismo 3D |
| 46 | [Revisão do ciclo da luz e cor](46-revisao-da-luz.md) | **done** (casco 0.47.1) | Mecanismo 3D |
| 47 | [Por onde se anda](47-por-onde-se-anda.md) | **done** (0.28.0) | Mecanismo 3D |
| 48 | [Por onde ir](48-por-onde-ir.md) | **done** (0.29.0) | Mecanismo 3D |
| 49 | [Revisão do ciclo da navegação](49-revisao-da-navegacao.md) | **done** (0.30.0) | Mecanismo 3D |
| 50 | [O bloco girado](50-o-bloco-girado.md) | **done** (0.31.0) | Mecanismo 3D |
| 51 | [Andar na rampa](51-andar-na-rampa.md) | **done** (0.32.0) | Mecanismo 3D |
| 52 | [O caminho e o arquivo](52-o-caminho-e-o-arquivo.md) | **done** (0.33.0) | Mecanismo 3D |
| 53 | [Revisão do ciclo da rampa](53-revisao-da-rampa.md) | **done** (0.33.1) | Revisão |
| 54 | [Ir junto com o chão](54-ir-junto.md) | **done** (0.34.0) | Mecanismo 3D |
| 55 | [Empurrar e espremer](55-empurrar-e-espremer.md) | **done** (0.35.0) | Mecanismo 3D |
| 56 | [O caminho que muda](56-o-caminho-que-muda.md) | **done** (0.36.0) | Mecanismo 3D |
| 57 | [Revisão do ciclo do chão que se move](57-revisao-do-chao-que-se-move.md) | **done** (0.37.0) | Revisão |
| 58 | [O terreno e os tiros](58-o-terreno-e-os-tiros.md) | **done** (0.38.0) | Mecanismo 3D |
| 59 | [Andar no terreno](59-andar-no-terreno.md) | **done** (0.39.0) | Mecanismo 3D |
| 60 | [O caminho no terreno](60-o-caminho-no-terreno.md) | **done** (0.40.0) | Mecanismo 3D |
| 61 | [O terreno do arquivo](61-o-terreno-do-arquivo.md) | **done** (0.41.0) | Mecanismo 3D |
| 62 | [Rente a uma face íngreme](62-rente-a-face-ingreme.md) | **done** (0.41.1) | Mecanismo 3D |
| 63 | [Revisão do ciclo do terreno](63-revisao-do-terreno.md) | **done** (0.41.2) | Revisão |
| 64 | [Olhar em volta](64-olhar-em-volta.md) | **done** (0.42.0) | Mecanismo 3D |
| 65 | [Só o que se vê](65-so-o-que-se-ve.md) | **done** (0.43.0) | Mecanismo 3D |
| 66 | [Revisão do ciclo da primeira pessoa](66-revisao-da-primeira-pessoa.md) | **done** (0.43.1) | roteiro da primeira pessoa |
| 67 | [Uma perna que alcança](67-uma-perna-que-alcanca.md) | **done** | Mecanismo 3D |
| 68 | [Os pés acham o chão](68-os-pes-acham-o-chao.md) | **done** | Mecanismo 3D |
| 69 | [Os pés de quem cai, e os do gigante](69-os-pes-de-quem-cai.md) | **done** | Mecanismo 3D |
| 70 | [Revisão do ciclo dos pés](70-revisao-dos-pes.md) | **done** (0.47.0) | roteiro dos pés na ladeira |
| 71 | [Não olhar o que está longe](71-nao-olhar-o-que-esta-longe.md) | **done** (0.48.0) | Desempenho |
| 72 | [Muitos contra um](72-muitos-contra-um.md) | **done** (0.49.0) | Navegação |
| 73 | [Revisão do ciclo do grupo](73-revisao-do-grupo.md) | in-progress | roteiro dos inimigos em grupo |

## Candidatas e estado dos gates

> **Desde 2026-12-27 esta seção é histórico.** Os gates de "2 evidências" abaixo
> seguem o critério antigo; o que decide agora é o
> [ADR 0004](../decisions/0004-evoluir-por-jogo-alvo.md). Os **vetos** da seção
> seguinte continuam valendo.

> O retrato do ecossistema INTEIRO (engine + casco + os 8 jogos, quem pariu
> cada módulo, o que está aberto e o que foi vetado) vive em
> [`.ai/ecossistema.md`](../ecossistema.md) — **atualizado junto com o sweep
> de cada jogo**, na mesma revisão de candidatas que alimenta esta seção.

Tasks que registram candidatas a crescer a engine para o aprendizado não se
perder entre os projetos. Um gate disparado autoriza desenhar a extração; não
autoriza promover política nem implementar uma API diferente da evidência real.
Ver [ADR 0002](../decisions/0002-criterio-de-promocao-anti-deposito.md).

- **18 (scene stack/overlays)** — **PROMOVIDA (0.11.0, 2026-07-28)**:
  `cengine::routing::SceneStack`, EXTRAÍDA do `delve::LayerStack` com o
  Bulwark como consumidor de validação. Duas das três políticas do desenho
  original não subiram (zero evidência em dois consumidores) e uma operação
  que faltava subiu (`replaceBottom`). **Limite registrado:** a regra "só a
  primeira camada ativa do topo recebe input" é correta para overlay MODAL e
  insuficiente para overlay clicável NÃO-modal — com ponteiro, "quem recebe o
  clique" é espacial, e `IScene::input()` não reporta consumo. Não corrigido
  por ter UM consumidor (critério 2).
  **O 11º jogo (Klondike, 2026-07-31) apostou nesta task e PERDEU a aposta:**
  sobreposição INTRA-superfície (12 pares de cartas se cobrindo) resolve em 9
  linhas com um dono só, e o jogo nem usa `SceneStack` — contribuição de
  evidência: zero. Mas trouxe **um argumento novo: hit-testing tem DIREÇÃO** —
  a área de acerto do mesmo objeto difere se o input está PEGANDO ou SOLTANDO
  (achado jogando: soltar no pé do leque morria em silêncio). Nem Bulwark nem
  Tactics podiam ter achado, porque neles o clique tinha um papel só; foi
  preciso um gesto com DUAS PONTAS. **Consequência: "sob o ponto" não é uma
  pergunta única — depende do PAPEL, que é vocabulário do jogo. Isso
  ENFRAQUECE a ideia de rotear por posição na engine.** A metade 3 (posição no
  vocabulário da engine) fechou com a task 27 na 0.14.0; restam a cascata, o
  input-puxado, e agora o papel.
  **O 2º consumidor bateu (Tactics, degrau 07, 2026-07-30) — e a resposta é
  NÃO corrigir**, com três razões que valem mais que a correção valeria:
  (a) os dois contornos têm FORMATOS DIFERENTES (no Bulwark a geometria vaza
  para a camada de baixo; no Tactics as camadas são passivas e quem roteia é a
  cena) — duplicata que diverge é sinal de PROBLEMA maduro, não de solução
  madura; (b) **reportar consumo não bastaria**: o input é PUXADO de uma fila
  global e `readMouseClick()` CONSOME, então numa cascata a primeira camada
  comeria o clique antes de decidir que não era dela — faltam ainda
  espiar-sem-consumir (ou input entregue em vez de puxado) e o vocabulário de
  posição, que é a **task 27**; a 18 está amarrada nela; (c) **correção de
  fato:** dizia-se aqui que o breaking em `IScene` era barato "porque o ADR
  0003 pina os jogos" — **errado**. O ADR 0003 congelou só 8puzzle e
  spaceinvaders; os outros sete compilam os FONTES da cengine do checkout
  irmão (`$(CengineRoot)core\src\...` no vcxproj), sem tag. Um breaking em
  `IScene` quebra o build de sete jogos. O gate agora espera um desenho que
  resolva as três metades juntas, não mais "um segundo consumidor".
- **[22 (resolução de colisão)](22-collision2d-resolution.md)** —
  **REDESENHADA pelo Cue (2026-08-03): a task estava MAL FORMULADA, e o 1º
  consumidor real de MTV mostrou por quê.** Ela vira duas:
  - **22a — `contact()` para CÍRCULOS: 1/2, com API DESENHADA.** O que falta não
    é "resolução" (que é política, como a própria task já concluíra) — é
    **detecção que devolve o suficiente para o jogo responder**. O
    `intersects(Circle, Circle)` calcula o vetor entre os centros e a distância,
    **e joga os dois fora** para devolver `bool`; separar exige exatamente eles.
    Por isso o jogo escolhido para exercitar a metade de mundo **não linkou o
    `collision2d`** — não por disciplina, por inutilidade. Evidência: cue,
    `src/cue/domain/Impacts.cpp`. Espera o segundo, pela fórmula de sempre.
  - **22b — penetração AABB / eixo-separado: FECHADA EM NEGATIVO.** Mario e zelda
    não querem MTV e nunca quiseram — já sabem o eixo e o sentido do movimento.
  E o argumento que fecha as duas, porque **dissolve a dúvida que segurava a
  task**: os dois números nunca foram do mesmo problema. O Cue usa as DUAS formas
  no mesmo passo e as duas estão certas — contra tabelas resolve eixo a eixo
  (duas restrições independentes, normais que SÃO os eixos), entre bolas resolve
  pela normal (uma normal só, quase nunca um eixo).
  > **O erro nunca foi usar os eixos: foi usá-los quando a normal não é um
  > deles.** Não há escolha de estratégia a fazer — a GEOMETRIA decide.
- **23 (câmera/viewport)** — **GATE DISPARADO (2/2)**: mario e zelda usam a
  mesma transformada mundo→janela e o mesmo culling; o Zelda adiciona rolagem
  vertical sem mudar o mecanismo. A candidata está pronta para desenho da
  extração. O SEGUIMENTO (âncora/limites/eixos) é feel e fica nos jogos.
- **24 (áudio como porta)** — **PROMOVIDA (0.9.0, 2026-07-16)**: o gate
  disparou com 2/2 (breakout + mario `0fab493`, cópias quase idênticas — o
  discriminador do input) e a porta subiu: `cengine::audio::Player` com
  `play(id)` e mais nada, backend segue nas plataformas. É a prova de que uma
  estacionada não é uma recusa: é uma espera com critério.
- **[26 (grade em pixels: célula ↔ pixel)](26-grid-pixel-mapping.md)** —
  **PROMOVIDA (0.14.0, 2026-07-30)**: `cengine::grid2d`. O gate disparou quando
  a VOLTA (`cellAt`) chegou a dois consumidores — a do tactics é a do bulwark
  linha a linha, mudando só o tipo inteiro. **Onde a grade COMEÇA não subiu**, e
  isso é a confirmação do corte da `camera2d`: os três jogos centralizam com a
  mesma conta e ainda assim ficou fora, porque o tactics já desvia dela (+20px
  pelo título) e o 8puzzle centraliza só em X. A IDA subiu de carona — sozinha
  não pagaria um módulo, mas os dois sentidos em lugares diferentes começam a
  divergir.
- **[27 (mouse como porta de input)](27-mouse-vocabulary-port.md)** —
  **PROMOVIDA (0.14.0, 2026-07-30)**: `cengine::input::Mouse`, irmã da porta de
  teclado da task 20. **O argumento não foi a contagem:** o segundo consumidor
  (tactics) usou a forma do primeiro (bulwark) **sem pedir nenhuma mudança de
  API** — que é o sinal mais forte que este filtro consegue dar. O casco
  (common 0.9.0) guarda a instância e delega, e `forgeui::MouseClick` continua
  existindo como alias, então nenhum jogo mudou uma linha.
- **[28 (arrastar na porta de ponteiro)](28-drag-vocabulary-port.md)** —
  **PROMOVIDA (0.15.0, 2026-08-03)**: `DragState` (estado) + `Drop` (edge) na
  `cengine::input::Mouse`. O gate estava escrito e foi cumprido ao pé da letra —
  o 2º consumidor (**cue**, degrau 06, a tacada por arrasto) usou **as duas
  leituras, os quatro campos de cada uma, e não pediu nenhuma mudança de API**.
  Três coisas que este ciclo produziu além da promoção:
  (a) **a previsão do ledger acertou**: "a forma provável já tem precedente — o
  par estado+edge é o MESMO do teclado" — são três portas de input com a mesma
  forma agora, e o arrastar é o caso em que a dualidade não é conveniência e sim
  necessidade (o MESMO aperto abre as duas leituras, e não dá para saber qual o
  jogador quis até ele soltar);
  (b) **uma recusa a opinar foi TESTADA em vez de só declarada** — o Klondike
  escreveu que a folga em pixels é política do jogo "porque depende do tamanho
  do alvo"; o cue escolheu 12 onde o Klondike usa 8, para um alvo de 20 pixels
  contra 90, e medindo outra pergunta ("quis mesmo tacar?" contra "errou o
  alvo?"). **Precedente: quando o mecanismo tem um número de tolerância, o
  número fica no consumidor;**
  (c) **o que o 2º consumidor notou de falta e decidiu NÃO pedir** — o `Drop`
  não carrega o instante em que o gesto começou. O cue mediu o caso (puxar
  enquanto as bolas rolam, soltar depois de pararem) e ficou de fora, porque é
  informação que o próprio jogo tem com um `bool`. O `SetCapture` segue no
  casco, como o ledger antecipou: o WndProc **é** o casco.
- **Undo por snapshot** — **MORTA na revisão do Klondike, com argumento.** O
  `Game` é mesa + `std::vector<Table>` e `undo()` restaura o topo; parece
  mecanismo puro e testável. Morre por dois motivos, e o primeiro já é lei da
  casa (revisão do Bulwark): *se não dá para descrever a candidata sem citar
  `std::vector`, é biblioteca padrão, não engine* — um `History<T>` seria
  `push_back`/`back`/`pop_back` embrulhados num nome. **O segundo é mais
  interessante: a parte difícil não é o container, é decidir O QUE entra no
  snapshot** (a mesa entra; o histórico não — uma mesa que se copiasse para
  dentro de si guardaria o histórico dentro do snapshot; os eventos não — ver a
  Emenda 2b). Nenhuma dessas respostas está no container. Evidência: **1/11**,
  nenhum outro jogo tem desfazer.
- **Interpolação (tween)** — **candidata NOVA e VETADA na revisão do Counter
  (2026-07-31), com contra-evidência.** A arte do 12º jogo pediu mover algo
  visual gradualmente até um alvo (a fila que anda, o cliente que sai de cena), e
  o `cengine::anim` não serve: ele é **clipe de QUADROS**, e tween é outro
  mecanismo. Mesmo assim não vira candidata, pelo mesmo formato do veto à busca
  em largura — **o segundo caso existe e escolheu o contrário**: mario
  (`camera/Camera.h:37`) e zelda (`camera/Camera.h:34`) **recusaram lerp por
  escrito, no próprio código** (*"sem lerp: o foco já se move suave, então a
  câmera também — rolagem suave sem inventar suavização"*), e o tactics recusou
  animação inteira (*"as peças ficam paradas até alguém movê-las"*). Contagem
  honesta: **zero implementações, três recusas** — e o jogo que quis também não
  escreveu.
  **O achado vale mais que o veto:** as recusas do mario e do zelda têm o mesmo
  motivo — **mundo contínuo não precisa de tween porque já É tween**. Quem
  precisaria são os jogos DISCRETOS, onde o estado dá SALTOS (uma fila que
  encolhe de um em um, uma peça que muda de casa). Logo: **interpolação é a
  primeira coisa da metade de MUNDO desta engine que um jogo DISCRETO pediria** —
  e é por isso que ela nunca apareceu, já que essa metade foi construída por
  jogos contínuos e os três últimos jogos são discretos. **Gate preciso:** um
  jogo discreto que ANIME a transição de estado, e que escreva o tween à mão.
- **`Path`/waypoint** — **1/2 e sem task aberta**: busca no ecossistema inteiro
  não achou outro jogo com movimento por waypoint. Registrado para não se
  perder; não vira task até existir o segundo.
- **Pool de efeitos transitórios** — **candidata MORTA na revisão do Bulwark,
  com argumento.** Star Force e Bulwark mantêm os dois uma lista de efeitos que
  nasce de evento, envelhece e some — parece 2/2. Não é: **a duplicação real já
  subiu na 0.12.0** (o embrulho que sabia quando a animação acabou virou
  `ClipDesc::loop` + `Animator::finished()`). O que sobrou dos dois lados são
  ~6 linhas de `std::vector`, e nem iguais (swap-and-pop vs `remove_if`), com
  payloads diferentes (`Vec2` vs distância escalar). **Lição para as próximas
  revisões: uma promoção bem feita esvazia a próxima candidata — o que sobra
  parece candidato pela silhueta e já é só idioma. Se não dá para descrever a
  candidata sem citar `std::vector`, é biblioteca padrão, não engine.**

- **25 (clip de animação de sprite)** — 1/2: o mario trouxe o `PlayerAnimator`
  (ciclo de frames dirigido pelo TEMPO: clip = frames + fps + loop). O
  spaceinvaders anima SEM relógio (a pose deriva do passo da marcha,
  `animFrame()`) — forma diferente, o mesmo sinal de divergência da 22. Espera
  um 2º jogo com ciclo de frames dirigido pelo tempo; a ESCOLHA do clip
  (Idle/Walk/Jump, facing) é política e fica no jogo.

## Consideradas e vetadas (política de jogo — NÃO reabrir sem argumento novo)

Padrões que se REPETEM entre os jogos e, ainda assim, **não sobem** — o veredito
já foi dado (ADR 0002: a duplicação é o custo aceito quando a forma se repete mas
o SIGNIFICADO é do jogo). Registrado aqui para ninguém reabrir "e isto, não é
candidato?" daqui a alguns jogos. O discriminador: o input subiu porque as 4
cópias eram o MESMO dado puro (o enum `Key`); os itens abaixo têm cópias
estruturalmente parecidas mas **semanticamente diferentes**. Semelhança de forma
≠ identidade de mecanismo.

- **Busca em largura sobre grade (pathfinding)** — levantada e vetada na MESMA
  revisão (Tactics, 2026-07-30). O `Board::reachable` dele é o primeiro
  pathfinding de verdade do ecossistema, é mecanismo puro e é testável sem tela
  — e mesmo assim não sobe, porque **os dois jogos com IA que navega recusaram
  pathfinding POR ESCRITO, no próprio código**: zelda (`World.cpp:394`, "sem
  pathfinding neste degrau: barrado numa parede ele desliza no outro eixo") e
  delve (`Dungeon.cpp:268`, "perseguição gulosa (...) encalhar numa quina é
  aceitável — e até útil: dá ao jogador um jeito de quebrar perseguição").
  Nenhum dos dois deixou de fazer por preguiça: **decidiram** que a perseguição
  gulosa era o comportamento certo. Se a engine tivesse um pathfinder, esses
  dois não o usariam. Mesmo formato do veto ao wrap-around: não é "ainda não há
  dois", é "o segundo caso existe e escolheu o contrário". Reabre se aparecer
  um jogo cuja IA PRECISE de caminho ótimo.
- **Recordes** (`Record` + `RecordService` + `RecordRepository` + `FileRecordRepository`)
  — em 4 jogos (8puzzle, spaceinvaders, asteroids, breakout), a MAIOR duplicação
  do ecossistema. Vetado explicitamente (asteroids task 05, breakout task 07):
  o que é um recorde, quantos guardar, a ordem (movimentos↓ do 8puzzle vs score↑
  dos arcades) e onde persistir são decisões DO JOGO. Confirmado por diff: as
  portas DIFEREM entre jogos — não é o mesmo mecanismo.
- **`PlaySession`** (carregador do resultado da última partida entre cenas) — em
  3 jogos, ~10 linhas, quase idêntico (score+wave/level). É um struct de valor,
  não um mecanismo: promover seria "um `shared_ptr` que o composition root já
  segura". O conteúdo (o que é um "resultado") é política.
- **Wrap-around / toro** (arena que dá a volta) — ficou no asteroids; fora de
  escopo declarado na task 17. Formato do mundo é política; sem 2º consumidor (o
  mario não dá a volta). Promover daria à engine uma opinião sobre o formato do
  mundo.
- **Física de plataforma** (gravidade/terminal, impulso de pulo, integração,
  resolução sobre grade de tiles — o `World` do mario) — avaliada ao FECHAR o
  mario (2026-07-16), a pedido do dono. Vetada em três camadas: as CONSTANTES
  são feel (kJumpSpeed=340 existe para o pulo dar ~4 tiles "a cara do
  original", e foi retunada em playtest); a INTEGRAÇÃO é trivial e cada jogo
  integra diferente (inércia do asteroids, reflexão do breakout, degraus do
  spaceinvaders, eixo-separado do mario); a RESOLUÇÃO já é a task 22, e a
  evidência inicialmente apontava contra (breakout e mario resolvem
  DIFERENTE). O Zelda depois forneceu a segunda evidência do recorte
  eixo-separado, registrada na task 22, mas não tornou gravidade, pulo,
  `grounded`, tiles one-way ou dano mecanismos genéricos. "Física na engine"
  continuaria congelando política e formato de mundo; apenas o núcleo comum de
  resolução pode ser reavaliado.
- **`Events` por quadro** (o struct de contadores que o World zera e preenche a
  cada `update` — `brk::Events` no breakout, `mario::Events` no mario) — o
  PADRÃO se repete (fatos, não sons; a cena decide o significado) e deve
  continuar se repetindo nos próximos jogos, mas os CAMPOS são o vocabulário de
  cada jogo (tijolos/vidas/fase vs pulo/moeda/pisão/bandeira). Mesmo caso do
  `PlaySession`: struct de valor, não mecanismo. O padrão é disciplina de
  projeto, documentada nas tasks dos jogos; não vira tipo da engine.

  **Emenda (revisão do Bulwark, 2026-07-28) — a disciplina ganhou uma REGRA:
  quem para de atualizar também tem de parar de reportar.** Dois jogos pagaram
  por ela, por caminhos diferentes: no Delve os eventos ficavam pendurados
  entre turnos (resolvido com o `turnCount` do `Dungeon`); no Bulwark
  `Match::update` parava o campo ao fim da partida e, com isso, parava de
  LIMPAR os eventos dele — o abate do último quadro congelava preenchido e o
  som tocava para sempre (`m_field.clearEvents()` na saída). Um problema só:
  **o tempo de vida do evento está amarrado ao do `update`, e todo lugar onde o
  `update` para é um lugar onde o evento mente.** Continua não virando tipo da
  engine — os campos seguem sendo vocabulário do jogo. Vira teste-padrão que
  todo jogo com eventos deveria ter e nenhum tinha: *depois do fim, os eventos
  estão vazios* (`AFinishedMatchStopsReportingFieldEvents`, no Bulwark).
  Detalhe que explica por que nenhuma suíte pegou antes: testes de fim de
  partida leem ESTADO (vida, entidades paradas), e estado parado está certo —
  **o bug só existe quando aparece o primeiro leitor de EVENTO.**

  **Emenda 2 (revisão do Tactics, 2026-07-30) — a regra sobe um nível.** O 10º
  jogo mostrou que "quem para de atualizar tem de parar de reportar" é o
  SINTOMA, e não a causa. A causa é **o tempo de vida do evento estar amarrado
  ao RELÓGIO**: quando está, todo lugar em que o relógio para é um lugar onde o
  evento mente. O Tactics é por turnos e não tem `update`; amarrar a limpeza a
  um relógio inexistente seria inventar um, então os eventos acumulam e **a
  LEITURA os consome** (`takeEvents`) — com isso o problema **deixa de ser
  possível**, e não apenas evitado. A regra completa:

  > O tempo de vida de um evento deve estar amarrado à **leitura**, e não ao
  > relógio. Quando depender do relógio, vale o corolário que o Bulwark pagou.

  **A nova não substitui a antiga — ela diz quando cada uma vale.** Amarrar à
  leitura custa: **um leitor só** (a segunda leitura vê vazio). Onde houver dois
  leitores, limpar no relógio volta a ser a forma certa. Segue não virando tipo
  da engine: os campos continuam sendo vocabulário de cada jogo.

  **Emenda 2b (revisão do Klondike, 2026-07-31) — a regra ganha uma segunda
  metade, e ela só era descobrível num jogo com UNDO.** O 11º jogo é o primeiro
  do ecossistema com desfazer, e o primeiro leitor de evento dele nasceu no
  mesmo jogo. Os dois juntos mostram que amarrar à leitura não basta: **o
  evento também precisa viver FORA do que se copia.** A `Table` é o que o
  snapshot guarda; um evento dentro dela seria restaurado junto com a mesa — e
  o som que acabou de acontecer sumiria, porque a cópia foi tirada ANTES dele.
  Por isso `klondike::GameEvents` mora no `Game`, ao lado do histórico e não
  dentro dele (`UndoDoesNotRewriteWhatAlreadyHappened`). A regra completa:

  > O tempo de vida de um evento deve estar amarrado à **leitura**, e o evento
  > deve viver **fora do que se copia**. Onde houver snapshot (undo, replay,
  > save), guardar evento dentro do que é copiado faz o passado ser reescrito
  > junto com o estado.

  Dito curto: **o undo restaura o ESTADO; ele não desfaz o PASSADO de quem está
  ouvindo.** É a mesma fronteira que aquele jogo já tinha desenhado para o que
  o jogador VIU — o conhecimento mora na cabeça dele, fora do domínio.

  **Refinamento (Counter, degrau 07, 2026-07-31):** o 12º jogo bateu no mesmo
  problema pelo outro lado — lá os eventos não podiam morar no `Day`, que a
  virada da noite DESTRÓI, senão o último instante do serviço (a fila indo
  embora porque o grão acabou) nunca chegaria ao leitor. Cópia e destruição são
  o mesmo caso, e a frase que cobre os dois é mais curta:

  > **O evento não mora no que não sobrevive ao leitor.**

  **Emenda 2c (Counter, degrau 08, 2026-07-31) — a pergunta que estava aberta
  desde o Bulwark FECHOU, e a resposta é que ela continha um erro.** O 12º jogo
  foi escolhido exatamente para testar se "a leitura consome" aguenta TRÊS
  leitores com tempos de vida diferentes (som que descarta, feed que guarda um
  pouco, relatório que acumula o dia). Tentando escrever os três:

  > **O relatório lê ESTADO. O som e o feed querem o MESMO instante, e por isso
  > são UM leitor com dois usos.**

  O relatório não *prefere* estado — ele **não pode** ler evento sem duplicar o
  domínio: o `DayClosing` já é o dia inteiro contado, e um acumulador de eventos
  chegaria nos mesmos números por um segundo caminho (o padrão que este
  ecossistema mata desde sempre, aqui com a cara mais inocente possível). E o
  feed não é um terceiro tipo de leitor: é uma VISTA construída a partir do
  mesmo instante que o som recebe. Em código, `readEvents()` chama `takeEvents()`
  **uma vez** e passa o mesmo valor aos dois usos.

  A regra que sai disso:

  > **Tempo de vida diferente é a assinatura de uma FONTE diferente, e não de um
  > leitor a mais.** Quem quer o instante lê evento; quem quer o total lê
  > estado; quem quer "os últimos N" constrói uma vista a partir do instante.

  **E o preço declarado desde o Tactics muda de natureza: "um leitor só" nunca
  foi uma limitação** — era a descrição de que existe **um ponto de leitura**, e
  distribuir dali para quantos usos houver é de graça. O que continua verdadeiro
  (e vale manter escrito) é que **duas leituras independentes do domínio no
  mesmo quadro não funcionam**: a segunda vê vazio. Isso é restrição de
  arquitetura, não defeito — e some quando o jogo aceita ter um ponto de
  leitura.

  Um subproduto, achado tentando dar som a tudo: **metade dos sons de um jogo
  não vem de evento.** Uns vêm do RETORNO da chamada que a própria cena fez
  (compra aceita/recusada — quem clicou já recebe a resposta), outros do ESTADO
  no fechamento. Forçar tudo a entrar pela porta dos eventos seria descrever a
  mesma coisa duas vezes só por uniformidade.

  E o Klondike deixou um subproduto que vale como método: **o "antes" que o
  undo já exige responde perguntas de evento de graça.** O destampe acontece
  dentro do movimento e o `Game` não o vê; fazer a `Table` reportar
  descreveria o destampe em dois lugares (o `faceDown` que encolheu e a
  bandeira dizendo que encolheu). Comparar as duas mesas não pode divergir do
  estado porque **é** o estado. O mesmo separa COMPRAR de RECICLAR, que são a
  mesma ação para as regras e sons diferentes para o ouvido.
- **Resultado com MOTIVO** (`BuildResult` no Bulwark, `StepResult`/
  `ActionResult` no Tactics, `MoveResult` no Klondike) — **QUATRO aparições, e
  mesmo assim não vira tipo da engine.** A recusa carrega por que foi recusada,
  e a tela transforma isso em frase ("coluna vazia só aceita rei" ensina
  paciência; "não pode" não ensina nada). Morre no critério 1 pelo mesmo motivo
  do `Events` por quadro: os MOTIVOS são o jogo — `NeedsKing`, `NeedsAce`,
  `WrongSuitOrRank` não significam nada fora da paciência. Fica registrado como
  **idioma da casa**, e vale registrar justamente porque quatro aparições é
  mais do que várias candidatas promovidas tiveram: a repetição de um PADRÃO
  não é a repetição de um MECANISMO, e confundir os dois é como um depósito
  começa.
- **Formatação de tempo** — o common já tem `formatMillis` (hh:mm:ss.mmm, do
  8puzzle) e o mario criou `ui::formatTime` (M:SS.cc) SEM reusar: os formatos
  divergem de propósito (cronômetro de puzzle vs HUD de arcade). Formato de
  exibição é feel; duas cópias com saídas diferentes não são o mesmo mecanismo.

Sweep de 2026-07-15 (ao fechar o degrau 2 do mario): nenhuma candidata nova além
das estacionadas acima; nenhum math/Vec2/RNG/timer próprio duplicado (os jogos
usam `collision2d::Vec2`).

Sweep de 2026-07-16 (ao fechar o mario completo — degraus 1-5, com goombas,
recordes por pontos/tempo e bandeira): nenhuma candidata nova; física de
plataforma avaliada e vetada (acima); tasks 22/23 seguem estacionadas com os
gates inalterados (o pisão no goomba REFORÇA a leitura da 22: mais um contato
resolvido com regra própria do jogo). A 24 promoveu logo em seguida (0.9.0).

Sweep de 2026-07-17 (revisão pós-0.9.0, antes do 6º jogo): uma candidata nova
na ENGINE — o clip de animação de sprite (task 25, estacionada 1/2, mario
`PlayerAnimator`). Duas candidatas novas no nível da PLATAFORMA, registradas no
backlog do platform-theforge-common (lá é a casa delas, não aqui): o backend
XAudio2 da porta de áudio (2 cópias idênticas: breakout + mario) e o escritor
de DDS dos geradores de atlas (3 cópias idênticas: spaceinvaders + breakout +
mario). Vetados novos abaixo: `Events` por quadro e formatação de tempo.

Sweep de 2026-07-18 (Zelda tasks 02–03 concluídas): a task 23 atingiu 2/2 e
está liberada para desenhar a extração de transformada+culling. A task 22
também chegou a 2/2 para resolução eixo-separada, mas a evidência não usa o MTV
proposto originalmente; antes de implementar, a candidata precisa ser
recortada pela comparação Mario×Zelda. Seguimento de câmera e regras de colisão
continuam nos jogos.

Sweep de 2026-07-22 (Star Force completo — sétimo jogo, um shmup de rolagem
vertical com massa de entidades e roteiro de conteúdo, os dois ângulos que a
task 06 pediu pra revisar ao fechar):

- **18 (scene stack/overlays)** — sem evidência nova: Star Force não tem
  pausa. Segue 1/2 (breakout).
- **22 (resolução de colisão)** — sem evidência nova: o combate é só
  DETECÇÃO (`collision2d::intersects`, bala mata no primeiro toque, sem
  empurrão/reflexo/grounded). Star Force não usa resolução eixo-separada
  nem MTV — não desloca nenhum dos dois lados do gate. Segue 2/2 pro padrão
  eixo-separado, 0/2 pro MTV, estacionada.
- **Broadphase de `collision2d` — pergunta fechada, resultado NEGATIVO.** A
  task 04 do Star Force (`.ai/task/04-roteiro-ondas-combate.md`) tinha um
  criterio pendente ("dezenas de entidades vivas nos picos sem soluço de
  frame — nada mediu ainda"). Medido agora pelos números do próprio jogo:
  11 torretas no total (`Area.cpp`), no máximo ~4 inimigos por entrada do
  roteiro com no máximo 2 entradas se sobrepondo em tela (`Wave.cpp`,
  gatilhos a cada ~90 unidades / 30 u/s de scroll ≈ 3s de intervalo), e no
  máximo ~5 balas da nave simultâneas em voo (cooldown 0.12s × 0.6s de
  travessia do campo a 300 u/s). `resolveCombat()` é um laço aninhado
  ingênuo bala×(inimigos+torretas) — no pico, algo como 5×19 ≈ 95 pares
  por quadro. Isso está muito longe de "dezenas" o bastante pra doer:
  nenhuma sessão de playtest (3 rodadas completas, tasks 05/06) relatou
  soluço. **Veredito: este jogo não gera evidência de necessidade de
  broadphase.** O naive O(n×m) do `collision2d::intersects` continua
  suficiente pro ecossistema inteiro até agora; a pergunta so volta se um
  jogo futuro tiver ordens de grandeza a mais de entidades simultâneas
  (bullet-hell de verdade, multidão de partículas etc.).
- **Roteiro dirigido por scroll/posição (`WaveScript`, task 04 do
  Star Force) — observação, SEM task própria ainda (0/2, primeira
  evidência).** O mecanismo — uma lista ordenada por limiar, `poll(progress)`
  devolve so as entradas cruzadas desde o último poll, sem redisparar — é
  genérico o bastante pra ser candidato um dia, mas a carga (`Formation`,
  `Edge`, contagem) é vocabulário do jogo, mesmo caso já visto em
  `Events`/`PlaySession`. O próprio código já registra isso (comentário em
  `Wave.h`: "se um segundo jogo dirigido por roteiro aparecer, o PADRÃO
  vira candidata"). Nenhum outro jogo do ecossistema tem esse formato
  (verificado por grep); fica registrado aqui só pra não se perder — não
  abrir task nova sem o segundo consumidor.
- **25 (clip de animação) — reforçada, sem promover nada de novo.** O
  `starforce::ExplosionAnimator` é o 3º consumidor real de `cengine::anim`
  (depois de mario/zelda), confirmando que SELEÇÃO/vocabulário ficam no
  jogo. Mas ele também é a PRIMEIRA evidência de uma forma diferente: o
  `Animator` da engine só sabe fazer loop (o `frame()` embrulha sozinho ao
  cruzar `frameCount`); a explosão precisa tocar as 3 células UMA VEZ e
  travar no último frame. O jogo resolveu por fora (wrapper com relógio
  próprio, `finished()` checado antes de `frame()` pra nunca expor o
  wrap interno) — decisão deliberada da task 05 de não mexer no
  `cengine::anim` por um único consumidor. Registrar como observação
  (1/2 nesta forma especifica de "play once"): se um segundo jogo
  precisar do mesmo "toca e trava", a comparação decide se um modo
  `loop=false` no `ClipDesc` vale a pena ou se o wrapper por fora
  continua sendo a resposta certa.
- **Áudio: nenhuma evidência nova pra porta** (`cengine::audio::Player`
  já promovida, 0.9.0) — Star Force é só mais um consumidor de
  `play(id)`. A receita de "cooldown próprio pro som do tiro pra não
  encher o pool de 8 vozes durante rajada contínua" é política de
  APRESENTAÇÃO do jogo (quando chamar `play`), não do backend
  (`forgeaudio`, que já faz round-robin das 8 vozes por design) — não
  meche no mecanismo, registrado só como nota pro próximo jogo com tiro
  automático, se algum precisar do mesmo ajuste.

Sweep de 2026-07-27 (Delve completo — oitavo jogo, o primeiro por TURNOS e o
primeiro escolhido POR uma task desta lista, a 18):

- **18 (scene stack/overlays) — as três condições do gate CUMPRIDAS, e mesmo
  assim não promove AINDA.** O Delve escreveu uma pilha de verdade
  (`delve::LayerStack`, cinco tipos de camada) e bateu as três: cena de baixo
  rodando atrás, 2+ camadas simultâneas, e overlay que sobrevive à troca da
  cena de baixo (descer um andar troca o mundo por baixo do HUD). Falta o
  **consumidor de validação** do critério 2 do ADR 0002 — mas ele vem por
  EXTRAÇÃO, não por uma segunda cópia manual: o próximo jogo que precisar de
  camadas extrai esta pilha e a exercita, como `forgeaudio` e `Write-Dds`
  fizeram. **O valor que ficou é outro
  e é maior: o desenho proposto na task foi desmontado por um consumidor
  real** — `updatesBelow` e `drawsBelow` têm ZERO evidência (todas as camadas
  sempre atualizam e desenham; congelar pela pilha teria destruído a evidência
  da 1ª condição), faltava `replaceBottom`, e a regra "só o topo recebe input"
  é insuficiente — o primeiro HUD empilhado deixou o jogo inteiro sem resposta,
  com a suíte verde. Detalhe na própria task 18, seção "Avaliação 2026-07-27".
- **22 (resolução de colisão) — não tocada.** O Delve não tem colisão nenhuma:
  movimento é índice de grade e "bater" é comparar coordenadas. Segue 0/2 pro
  MTV.
- **25 (clip de animação) — não avança.** O Delve é o 2º consumidor de
  `cengine::anim` mas usa clip em LOOP (idle de 2 quadros do inimigo). A forma
  "toca uma vez e trava" que o Star Force registrou continua 1/2.
- **Turno sobre o `update(dt)` de passo fixo — pergunta fechada, resultado
  NEGATIVO.** O plano do Delve mandava vigiar se um domínio que só muda de
  estado em bordas de input forçaria alguma mudança no loop. **Não forçou
  nada**: a `Dungeon` não vê `dt`, o `update(dt)` das cenas ficou servindo só
  à animação, e o loop hospedou o gênero sem uma linha alterada. Turno não
  pede nada do laço de tempo.
- **`cengine::audio` (0.9.0) e `cengine::anim` (0.10.0) — 3º e 2º consumidores,
  sem uma linha de mudança.** Confirmam as duas portas num gênero novo.

Sweep de 2026-07-31 (Klondike completo — décimo primeiro jogo, uma paciência; o
primeiro escolhido SEM dívida, por ser o pior caso de input com ponteiro):

- **Zero promoções, e é o resultado certo.** O jogo entregou três achados em
  vez de código: hit-testing tem DIREÇÃO (na 18, acima), o evento não pode
  morar dentro do que o undo copia (Emenda 2b, acima) e "cor escolhida contra
  um fundo provisório é dívida silenciosa" — este último nota de projeto, não
  candidata.
- **A aposta que escolheu o jogo ERROU, e o erro estava na frase.** O plano
  apostou que N alvos sobrepostos "numa tela só" produziriam o desenho da 18 —
  e "numa tela só" é exatamente o que faz não ser aquele problema.
  Sobreposição INTRA-superfície é DESENHO (nove linhas, um dono só);
  sobreposição ENTRE camadas é ARQUITETURA. São homônimos. **Lição de método:
  uma aposta só vale se a frase que a enuncia sobreviver ao jogo.**
- **Duas candidatas novas, ambas 1/2 e nenhuma com task aberta:** o vocabulário
  de DRAG (acima) e a máscara ASCII dos tools de atlas (essa fica no ledger do
  `platform-theforge-common`, que é a casa do `Paint.ps1`).
- **Uma candidata nova MORTA com argumento:** undo por snapshot (acima).
- **O que ele NÃO usou desenha a forma da engine.** O domínio do Klondike não
  linka NENHUM módulo da cengine, e o jogo inteiro usa quatro: `core`,
  `routing`, `input`, `audio`. Ficaram de fora os quatro módulos de MUNDO 2D, e
  cada um por um motivo: `collision2d` (paciência não faz geometria — é
  retângulo contendo ponto), `camera2d` (a mesa cabe na janela), `anim`
  (segundo jogo seguido sem animação — jogo de tabuleiro não anima) e `grid2d`
  (as pilhas têm geometria, mas não é grade de células iguais: o leque avança
  30px e a carta mede 44px, então elas se cobrem). **A engine tem uma metade de
  MUNDO e uma metade de APLICAÇÃO, e os dois últimos jogos usaram quase só a
  segunda.** Não é lacuna de nenhum lado — é previsão de onde as próximas
  candidatas devem aparecer.
- **A pergunta de escolha do próximo jogo volta a ter resposta**, e ela veio dos
  dois últimos jogos declararem o MESMO preço: **dois leitores de evento**. O
  desenho "a leitura consome" foi registrado com preço explícito nas duas vezes
  que apareceu (Tactics e Klondike) — *um leitor só; a segunda leitura vê
  vazio* — e nas duas o leitor era a cena traduzindo em som. Um jogo com dois
  leitores (som + log de ações, som + replay, som + estatística) decide se o
  desenho aguenta. É o caso que falta para fechar a discussão dos eventos,
  aberta desde o Bulwark.

Sweep de 2026-07-31 (Counter completo — décimo segundo jogo, uma barraca de café
por dias; o primeiro em dois jogos escolhido por uma DÍVIDA de verdade):

- **A dívida foi PAGA, e a resposta corrigiu a pergunta.** Ver a Emenda 2c
  acima. Em uma linha: *tempo de vida diferente é a assinatura de uma FONTE
  diferente, e não de um leitor a mais* — e "um leitor só" nunca foi limitação,
  era a descrição de que existe um PONTO de leitura.
- **Uma promoção, e no casco:** `Paint-Mask` (common 0.11.0), com este jogo como
  segundo consumidor da máscara ASCII que o Klondike deixou registrada. **A
  fórmula "o próximo jogo EXTRAI, não copia" fechou um ciclo completo pela
  quarta vez** (depois de `forgeaudio`, `Write-Dds` e o próprio `Paint.ps1`), e
  em nenhum momento existiu uma segunda cópia manual.
- **Uma candidata nova, vetada com contra-evidência:** interpolação (acima).
- **A persistência NÃO virou a 3ª evidência do repositório-de-arquivo.** O que
  ficou parecido com o `FileRecordRepository` foram quinze linhas de `fstream`;
  o que este jogo precisou (formato versionado, recusa total, tudo-ou-nada na
  leitura) não existe naqueles dois, porque **recorde perdido não machuca
  ninguém**. É a versão `fstream` da lei do `std::vector`. E a interface não
  nasceu, de propósito, mesmo com os irmãos tendo uma.
- **O idioma "resultado com MOTIVO" ganhou a sua exceção**, na 6ª e 7ª
  aparições: `setPrice` devolve `bool` porque há UM jeito só de falhar. **A
  regra não é "sempre enum": é "o motivo importa quando há mais de um".** Vale
  ter isso escrito antes que a repetição vire reflexo.
- **Terceiro jogo seguido usando só a metade de APLICAÇÃO** (core, routing,
  input, audio), e agora com uma explicação: a metade de MUNDO foi construída
  por jogos CONTÍNUOS, e os três últimos são discretos.
- **O achado do Klondike (hit-testing tem DIREÇÃO) segue com UM consumidor** —
  registrado no `CounterPanel.h` deste jogo: aqui um botão tem um papel só, os
  botões não se sobrepõem, e não há gesto com duas pontas. **Este jogo não conta
  como segundo.**
- **A pergunta para o 13º jogo**, na forma mais afiada que este ciclo produziu:
  depois de três jogos discretos, o eixo que o ecossistema não visita há muito
  tempo é o do **movimento contínuo** — que é justamente onde moram as
  candidatas mais antigas (a 22 e o resto da metade de mundo). Não é dívida; é o
  eixo com maior chance de produzir evidência, que é a pergunta certa quando não
  há dívida.

Sweep de 2026-08-03 (Cue completo — décimo terceiro jogo, uma sinuca; escolhido
por um EIXO, e não por uma dívida):

- **Uma promoção, e ela estava PLANEJADA:** o vocabulário de DRAG subiu
  (`cengine 0.15.0`, task 28; `common 0.12.0`), com o 2º consumidor usando as
  duas leituras e os quatro campos de cada uma **sem pedir mudança de API**. A
  fórmula "o próximo jogo EXTRAI, não copia" fechou o **quinto** ciclo completo.
- **Precedente novo:** *quando o mecanismo tem um número de tolerância, o número
  fica no consumidor* — Klondike usa 8 px (carta de 90, "errou o alvo?"), cue usa
  12 (bola de 20, "quis mesmo tacar?"). Foi a **primeira vez que uma recusa a
  opinar foi TESTADA** por um segundo caso, em vez de só declarada.
- **A task 22 foi REDESENHADA, e não destravada.** Ver acima e o arquivo dela.
  Em uma linha: *o erro nunca foi usar os eixos — foi usá-los quando a normal não
  é um deles*. A 22a (`contact()` para círculos) fica 1/2 com API desenhada; a
  22b (AABB) fecha em NEGATIVO.
- **O achado que ninguém esperava: a metade de MUNDO nunca foi PERGUNTADA.** A
  revisão do Counter escolheu este jogo para descobrir se ela envelheceu bem, e a
  resposta é que a pergunta não pode ser respondida — o jogo mais contínuo do
  ecossistema linkou **zero** dos quatro módulos dela, e só UM foi rejeição
  (`collision2d`: responde em `bool`). Os outros três não se aplicam: a mesa cabe
  na tela (`camera2d`), uma bola não tem quadros (`anim`), e sinuca é o oposto de
  uma grade (`grid2d`).

  > **"Contínuo" nunca foi o eixo certo para prever o uso da metade de mundo.**
  > As perguntas que predizem são outras três: *o mundo é maior que a tela? as
  > coisas têm quadros? o espaço é discreto?* — e nenhuma delas tem a ver com
  > contínuo ou discreto.

  Isso corrige a expectativa que escolheu este jogo. O eixo estava errado — mas o
  jogo foi certo assim mesmo, porque foi ele que descobriu o erro.
- **Interpolação: QUARTA recusa, e da direção prevista.** O Counter previu que
  mundo contínuo não precisa de tween porque já É tween; o jogo mais contínuo de
  todos confirmou, sem uma linha de interpolação no repositório. Registrar uma
  previsão que se confirma vale tanto quanto registrar uma promoção (a mesma
  lição do `Cooldown do som de tiro`). O gate segue: **um jogo DISCRETO que ANIME
  a transição de estado.**
- **A terceira fonte de som**, que o Counter não tinha: além do evento e do
  retorno de chamada, a **BORDA de um estado** (a mesa que dormiu, a mesa limpa).
  `settled()` e `finished()` são estados, e um estado consultado todo quadro
  tocaria um som por quadro para sempre. Daí: **evento e estado não são a mesma
  coisa vista de ângulos diferentes — quem lê estado é responsável por achar a
  borda.**
- **O achado do Klondike (hit-testing tem DIREÇÃO) segue com UM consumidor.**
  Aqui o alvo é um círculo, e só um; não há sobreposição nem cascata. **Este jogo
  não conta como segundo** — pelo mesmo motivo que o Counter não contou.
- **A pergunta para o 14º jogo** não é mais "que eixo falta". Um jogo com **mundo
  maior que a tela e personagens animados** exercitaria as duas metades que
  dormem há sete jogos (`camera2d` e `anim`, últimas usadas no zelda, o 6º) — e,
  se tiver colisão circular, fecha a 22a de quebra.

## Ciclo 0.16.0 — a terceira dimensão (task 29) — **ENTREGUE 2026-09-06**

Aberto pelo lab **`diorama`**, que existe para quebrar o teto que o **Vigil**
mediu ao fechar o degrau 24. A divisão de trabalho segue os ADRs 0001 e 0002, e
vale a pena declará-la em voz alta porque a tentação é grande:

| o que | onde | por quê |
|---|---|---|
| depth buffer, malha na GPU, shader com SRT, material, textura, skinning | **casco** (`platform-theforge-common`, tasks 09-14) | ADR 0001: *a cengine não escolhe biblioteca gráfica* |
| view/projection/unproject, o giro da câmera | **cengine** (task 29, `camera3d`) | mecanismo puro, testável sem GPU, com dois consumidores |
| a cena, os assets, a conferência contra o Blender | **`diorama`** | é o consumidor |

> **A cengine não vira uma engine 3D — ela ganha a terceira dimensão na metade
> de MUNDO.** O que "suporta jogos 3D" significa aqui é o par: engine com o
> vocabulário de mundo em três eixos, casco com o pipeline. Empurrar o pipeline
> para dentro da engine exigiria revisar o ADR 0001 por escrito, e a
> contrapartida seria perder a propriedade que ela nunca perdeu em 15 releases.

A task 29 nasce com **extração autorizada** pela fórmula *"o próximo consumidor
extrai, não copia"* — o mesmo caminho do bulwark, e das cinco promoções que ela
já produziu. Evidência 1/2 escrita à mão no Vigil (`app/Camera.h` +
`ForgeMalha.h`); o `diorama` é o 2º, no degrau 05, e paga o pedágio da Emenda 1
do ADR 0002 (a suíte encarna o caso do consumidor congelado).

### Fechado: `cengine::camera3d` na 0.16.0

`Orbit` + `eye`/`view`/`orthographic`/`perspective`/`multiply`/`unproject`,
módulo opt-in (`CENGINE_BUILD_CAMERA3D`), sem dependência de outro módulo.
**15 testes, nenhum abre janela**; suíte completa em 167, todos passando.

Quatro deles são o pedágio da Emenda 1 — transcrevem os números do
`vigil/src/vigil/app/Camera.h` com a origem citada (o achatamento 2:1 em 30
graus, o retângulo alinhado sem giro, o losango com giro de 45, a câmera a prumo
que não achata nada).

**A entrega trouxe uma decisão que o esboço não tinha: a CONVENÇÃO.** Mundo +Y
para cima e **destro** (glTF), vista olhando -Z, profundidade de recorte em
[0,1]. Matriz canhota sobre malha destra desenha a cena **espelhada** — e
espelhado continua parecendo certo até haver com o que comparar. Há um teste só
para isso, e o consumidor 2 já tinha o sintoma sem saber: ele precisava de
`FRONT_FACE_CW` no descarte de face, que era a cena espelhada se anunciando.

## Legenda de status

Marque no topo de cada arquivo conforme avança:
`todo` → `in-progress` → `done`
