# Revisão arquitetural — cengine · platform-theforge-common · diorama

> **Data:** 2026-09-07
> **Escopo:** os três projetos do plano de *trabalho*. Os 14 jogos, o `vigil`, o
> `creative-lab`, o `entity-behavior-lab` e o `The-Forge` são REFERÊNCIA e não
> foram avaliados.
> **Método:** leitura de código. Nada foi buildado nem executado.

## Estado

**Grupo 1 fechado em 2026-09-07** — 9 achados que se provam com TESTE:
`1.2` `2.1` `2.2` `2.3` `2.6` `2.9` `2.10` `2.12` (cengine 0.17.0) e `4.6`.
Suite da cengine 167 -> 190; 16 dos 23 testes novos medidos contra o codigo
anterior, onde falham.

**Grupo 2 fechado em 2026-09-07** — 12 achados que se provam por COMPILACAO:
`3.4` `3.5` `3.6` `3.7` `3.8` `3.11` `3.12` `3.13` `3.14` (casco) e `4.2` `4.4`
`4.5` (diorama).

**Grupo 3 fechado em 2026-09-07** — e ele se partiu em duas metades:

*Cinco deixaram de precisar de decisao* quando alguem mediu: `1.3` `2.7` `2.8`
`4.1` `4.3`. O caso exemplar e o `4.3` — a pergunta "o contrato de teclado deve
ser forte ou fraco?" parecia de gosto e era de FATO: **15 dos 15 jogos leem um
evento por `input()`, nenhum drena**. O lab era o unico fora.

*Oito viraram proposta escrita*, no formato de task do proprio repo, com as
saidas e o custo de cada uma — sem escolher por voce:

| task | cobre |
|---|---|
| `cengine/.ai/task/30-dependencia-partida.md` | `1.1` |
| `cengine/.ai/task/31-collision2d-a-borda.md` | `2.4` |
| `cengine/.ai/task/32-vocabulario-das-portas.md` | `2.5` `2.11` `1.4` |
| `platform-theforge-common/.ai/task/21-o-casco-como-biblioteca.md` | `3.1` `3.2` |
| `platform-theforge-common/.ai/task/20-liberar-malha-e-material.md` | `4.7` (task que ja existia) |
| `platform-theforge-common/.ai/task/23-o-props-declara-o-que-exige.md` | a metade do `1.1` que e do casco (2026-09-13) |

**Dois achados meus foram CORRIGIDOS pela medicao** — ver os blocos do `1.1` e do
`2.8`. O `1.1` estava errado sobre a cengine (ela e pinada por `GIT_TAG`; o que
esta partido e o `.exe` versus os testes), e a solucao do `2.8` quebraria 13
jogos.

**Grupo 4 — sem reproducao, seguem em aberto:** `3.3` (device lost), `3.9` (o
teto de texto), `3.10` (a corrida do atlas, marcada como suspeita).

**Correcao de escopo em 2026-09-13:** o `1.1` teve a solucao reescrita — ela
estava prescrevendo trabalho em `.vcxproj`, que e artefato do The-Forge e nao da
cengine. Ver o bloco no fim daquele achado. As tres tasks da cengine (30, 31, 32)
e as tres do casco (21, 22, 23) tambem **nao estavam nos indices** dos
respectivos `.ai/task/README.md`, e foram acrescentadas.

Estado das suites: cengine **190/190**, diorama **15/15**. O `DioramaForge`
compila as 11 unidades de traducao e o FSL; o link nao fecha por `Renderer.lib`,
que e a linha de base (exigiria buildar o The-Forge).


## O que foi lido

| projeto | arquivos |
|---|---|
| `cengine` | `core/` (5 headers + `EngineManager.cpp`), os 8 módulos (`routing`, `input`, `collision2d`, `camera2d`, `camera3d`, `grid2d`, `anim`, `audio`), os `CMakeLists.txt`, `CHANGELOG.md` |
| `platform-theforge-common` | `TheForgeWindowManager.{h,cpp}`, `ForgeFrame.h`, `ForgeUi.{h,cpp}`, `ForgeSpriteUi.{h,cpp}`, `ForgeLineUi.{h,cpp}`, `ForgeMesh.h`, `ForgeMeshDesc.h`, `ForgeAudio.{h,cpp}`, `Format.h`, `TheForgeCommon.props`, os `.fsl`/`.srt.h` do `mesh` |
| `diorama` | `main_theforge.cpp`, `app/` (`CenaDoDiorama`, `GerenteDeCenaUnica`, `RigDoBlender`), `platform/.../ForgeMalhaScene.{h,cpp}`, `CMakeLists.txt`, `test/CMakeLists.txt` |

## Ordem de ataque sugerida

1. **1.2 + 3.4 + 4.1** — três correções de uma linha cada, defeitos verificáveis, risco zero.
2. **2.1** (`unproject` com `t < 0`) — bug de lógica com teste faltando, no módulo mais novo.
3. **3.5, 3.6, 3.11** — os caminhos de falha do casco falhando calados: a doutrina da casa violada pelo próprio código que a escreveu.
4. **3.12** — o modo de conferência do lab deixou de medir o que existia para medir.
5. **1.1** — o problema estrutural. Os outros vão continuar reaparecendo enquanto três repositórios se acharem pelo caminho relativo.

## Índice por severidade

| id | onde | problema | peso |
|---|---|---|---|
| 1.1 | os três | **dependência PARTIDA**: o `.exe` e os testes veem cengines diferentes | estrutural |
| 1.2 | cengine | versão desencontrada: CMake 0.15.0 × CHANGELOG 0.16.0 | alto |
| 1.3 | diorama | compila `.cpp` da cengine, em C++20 contra um módulo que exige C++23 | alto |
| 1.4 | os três | dois tipos `Mat4` sem ponte oficial | médio |
| 2.1 | cengine | `unproject` devolve `true` para ponto atrás da câmera | alto |
| 2.2 | cengine | no polo, `view()` ignora o `yaw` em silêncio | médio |
| 2.3 | cengine | guardas de matriz inconsistentes / falha silenciosa | médio |
| 2.4 | cengine | `collision2d` responde a borda de dois jeitos | médio |
| 2.5 | cengine | `audio::Player` obriga todo implementador a lembrar de um `using` | médio |
| 2.6 | cengine | validação de nulo inconsistente entre 4 classes | médio |
| 2.7 | cengine | risco de ciclo de `shared_ptr` no roteamento | médio |
| 2.8 | cengine | `const` que mente — **metade retratada** (o do `FlowRouter` é desenho) | baixo |
| 2.9 | cengine | entrada descartada sem contador | médio |
| 2.10 | cengine | `SceneStack`: camada removida ainda recebe o quadro | baixo |
| 2.11 | cengine | `draw()` × `render()` para a mesma fase | baixo |
| 2.12 | cengine | `CMakeLists.txt` da raiz com texto corrompido (BOM + mojibake) | baixo |
| 3.1 | casco | o casco não é objeto; construtor já escreve nos globais | alto |
| 3.2 | casco | `exit(EXIT_FAILURE)` dentro de biblioteca | alto |
| 3.3 | casco | `acquireNextImage` sem checar retorno | alto |
| 3.4 | casco | a `.props` não lista `ForgeAudio.cpp` | alto |
| 3.5 | casco | `forgemesh`: vazamento no caminho "a ponte se desligou" | médio |
| 3.6 | casco | `forgemesh::draw` com handle inválido é mudo | alto |
| 3.7 | casco | três irmãos, três políticas de estouro | médio |
| 3.8 | casco | pontes 2D sem a guarda de "fora do quadro" | médio |
| 3.9 | casco | o teto de ~143 textos é consequência do desenho | médio |
| 3.10 | casco | `forgesprite` lê o tamanho do atlas antes do `wait` *(suspeita)* | médio |
| 3.11 | casco | `ForgeAudio`: falha no `init()` deixa o COM inicializado | médio |
| 3.12 | casco | modo de conferência não confere mais o que prometia | alto |
| 3.13 | casco | tangente ausente não é detectada — **parcial** (a 2ª metade virou task 22) | médio |
| 3.14 | casco | comentário órfão, `mStride` implícito, `unload` sem zerar | baixo |
| 4.1 | diorama | subsistemas do processo morrem antes dos objetos que os usam | alto |
| 4.2 | diorama | handles da cena são globais de arquivo | baixo |
| 4.3 | diorama | a cena viola o contrato da porta de teclado | médio |
| 4.4 | diorama | o HUD compara números que não são comparáveis | médio |
| 4.5 | diorama | quarta cópia dos números da referência | médio |
| 4.6 | diorama | `kMeiaVolta` vale um quarto de volta | baixo |
| 4.7 | diorama | nada libera malha nem material | médio |

---

# 1. Problemas que atravessam os três projetos

## 1.1 — A dependência PARTIDA: o `.exe` e os testes veem cengines diferentes

- [ ] pendente — **proposta escrita:** `cengine/.ai/task/30-dependencia-partida.md`
- [ ] **ESCOPO CORRIGIDO em 2026-09-13** — a task 30 foi reescrita e ganhou uma
  irma no casco (`23-o-props-declara-o-que-exige.md`). Ver o bloco no fim deste
  achado.

> **CORRIGIDO em 2026-09-07.** O texto original dizia *"cengine e casco são
> checkouts irmãos em disco… não há pinagem"*. Isso estava **errado sobre a
> cengine**, e eu o inferi do `diorama/CMakeLists.txt` e da regra escrita no ADR
> 0003, sem medir os consumidores. Medido, o quadro é outro — e pior.

**O que a medição mostra.** Cada jogo declara a cengine DUAS VEZES, por dois
caminhos que não conversam:

| lado | como acha a cengine | versão |
|---|---|---|
| CMake (domínio + testes) | `FetchContent` do GitHub | **pinada por `GIT_TAG`** |
| `.vcxproj` (o executável) | `$(GameRoot)..\cengine\` | **o que estiver em disco** |

E o `.vcxproj` não linka a cópia pinada: ele **compila os `.cpp` da árvore de
trabalho**. Do `bulwark`:

```
GIT_TAG 0.13.0                                     <- o que os testes provam
CengineRoot)core\src\EngineManager.cpp             <- o que o .exe roda
CengineRoot)modules\routing\src\GameManager.cpp
CengineRoot)modules\routing\src\SceneStack.cpp
CengineRoot)modules\input\src\Keyboard.cpp
...
```

**Consequência, medida em 12 jogos:** a suíte de um jogo prova o comportamento de
uma versão da cengine, e o executável dele roda outra. Não é "falta pinagem" — é
**pinagem que existe e não cobre o binário**.

Pinagem por `GIT_TAG` (todos, no lado CMake): 8puzzle e spaceinvaders 0.5.0;
asteroids e breakout 0.8.0; mario-bros 0.9.0; zelda, starforce e delve 0.10.0;
bulwark e tactics 0.13.0; klondike e counter 0.14.0. Cue, fold, vigil e diorama
não usam a cengine no CMake — só no `.vcxproj`, portanto **só** pela árvore.

**O casco, esse sim, confirma o apontamento original:** `CommonRoot =
$(GameRoot)..\platform-theforge-common\` nos 14 `.vcxproj`, sem versão em lugar
nenhum. Ele é a única dependência do ecossistema sem nenhuma forma de pinagem.

**Consequência imediata, e ela é deste trabalho:** as correções do Grupo 1
(`RouterInMemory`, `GameManager`, `SceneRepository`, `SceneStack`, `Keyboard`)
**já estão no caminho de compilação do executável dos 12 jogos** — enquanto as
suítes deles continuam provando 0.13.0/0.14.0. Varri os jogos por padrões que as
guardas novas passariam a recusar (`requestState(nullptr)`, `registerFactory`
com factory vazia, construção com router nulo): **nenhuma ocorrência**. A mudança
de `SceneStack` alcança bulwark e delve, e é a única com efeito observável.

**Solução:** ver a task 30. As saídas possíveis estão lá, e a escolha é do dono.

### FECHADO EM NEGATIVO (2026-09-13)

> Decisão do dono: *"os 12 jogos já feitos não serão tocados. Servem de
> histórico de estudo."*

A divergência entre a suíte e o `.exe` de um jogo só se manifesta se alguém
**recompilar** aquele jogo. O ADR 0003 já dizia que jogo estacionado não é
recompilado; o que mudou é que isso deixou de ser suposição operacional e virou
**decisão declarada**. Não há, nem haverá, o evento que expõe o defeito.

**O resíduo útil já está feito**, e é um padrão em uso no `diorama`: pina-se por
TAG o que se consome (cengine 0.17.0), e confere-se por VERSÃO o que se constrói
junto (casco 0.22.1). Ver o fim de `cengine/.ai/task/30`.

### Correção de ESCOPO (2026-09-13) — a solução estava no repo errado

A saída (A) da versão original desta task propunha *"o `.vcxproj` passa a apontar
o `CengineRoot` para `_deps`"* — uma edição em 12 `.vcxproj` de jogos, prescrita
por uma task **da cengine**.

O dono apontou o problema, e ele procede: **`.vcxproj` é artefato do The-Forge,
não da cengine.** Ele existe porque o jogo linka contra a cadeia de build do
The-Forge (`TF_Shared.props`, o `LibraryPath` da solution `Unit_Tests`, o
`fsl.targets`, os exports do Agility SDK). Nada disso é assunto da engine.

**Medido:** a cengine não tem nenhum artefato MSBuild escrito à mão — os
`.vcxproj` sob `build/` são gerados pelo CMake, em pasta ignorada. Ela publica
**uma** forma de ser consumida e tem **duas** classes de consumidor.

**O fato do achado continua inteiro.** O que estava errado era de quem é o
mecanismo. A regra que decide já existia, e veio da task 16 do casco: *quem tem
os arquivos é quem os descreve*. Então:

| repo | o que lhe cabe |
|---|---|
| **cengine** (task 30, reescrita) | publicar-se para MSBuild como já se publica para CMake, e expor a versão de forma conferível. **Isso vale nas duas saídas** |
| **casco** (task 23, nova) | o `.props` declarar o que o casco **EXIGE**, e não só o que ele tem |

A task 23 fecha um buraco que esta medição revelou de passagem: os cabeçalhos
**públicos** do casco (`ForgeUi.h`, `ForgeAudio.h`, `TheForgeWindowManager.h`)
incluem `<cengine/...>`, mas o `TheForgeCommon.props` declara *"nada da
cengine"*. Quem importa o `.props` e nada mais **não compila** — hoje ninguém
tropeça porque todo `.vcxproj` supre o include à mão, herdado do molde original.
**O `.props` está sendo carregado por uma linha que ele não declara.**

E a saída (B), `install()` + `find_package`, segue descartada pela mesma razão de
antes: MSBuild não fala `find_package`.

## 1.2 — A versão da cengine já desencontrou

- [x] **RESOLVIDO em 2026-09-07** — cengine 0.17.0 — `project(... VERSION 0.17.0)` + `VersionTest` conferindo o CHANGELOG

`CHANGELOG.md:8` diz `## [0.16.0]`; `CMakeLists.txt:3` diz `project(cengine VERSION 0.15.0)`.
O número existe em dois lugares e um ficou para trás.

**Solução:** uma fonte só. O `project(... VERSION ...)` manda, e um teste (ou script de release)
confere que a primeira seção do CHANGELOG bate. Melhor ainda: gerar um `cengine/Version.hpp` a
partir do CMake, para o consumidor poder conferir em compile time.

## 1.3 — O `diorama` compila um `.cpp` da cengine, com outro padrão de C++

- [x] **RESOLVIDO em 2026-09-07** — diorama — `add_subdirectory` + `cengine::camera3d` como ALVO; C++23; suite 15/15

`diorama/CMakeLists.txt:41` adiciona `${CENGINE_ROOT}/modules/camera3d/src/Camera.cpp`
diretamente ao alvo do lab. Duas consequências:

- o lab define `CMAKE_CXX_STANDARD 20` (linha 23), mas a cengine declara
  `target_compile_features(... cxx_std_23)` — **o módulo é compilado num padrão diferente do que
  o dono dele exige**. Hoje funciona porque `Camera.cpp` não usa nada de C++23;
- no dia em que `camera3d` ganhar um segundo `.cpp`, o lab quebra no link — a mesma classe de
  defeito que a task 09 do casco documentou.

**Solução:** `add_subdirectory(${CENGINE_ROOT} cengine-build)` com só `CENGINE_BUILD_CAMERA3D=ON`
e `target_link_libraries(diorama_app PUBLIC cengine::camera3d)`. Quem sabe quais arquivos o
módulo tem é o módulo.

## 1.4 — Existem dois `Mat4` e nenhuma ponte oficial

- [ ] pendente — **proposta escrita:** `cengine/.ai/task/32-vocabulario-das-portas.md (secao C)`

`cengine::camera3d::Mat4` (16 floats, coluna-maior) e o `mat4` do ModifiedSonyMath. A tradução
(`paraForge`) mora num namespace anônimo dentro de `ForgeMalhaScene.cpp:44`, ou seja, **cada
consumidor futuro vai reescrevê-la**. Num ecossistema cujo risco número um documentado é "trocar
uma convenção produz uma imagem plausível e errada", essa é a peça que menos pode ser copiada.

**Solução:** `forgemesh::setCamera` recebendo `const float (&colunaMaior)[16]` (ou um overload),
com a conversão feita uma vez dentro do casco e um teste que compare os 16 elementos.

---

# 2. cengine

## 2.1 — `unproject` devolve `true` para um ponto ATRÁS da câmera

- [x] **RESOLVIDO em 2026-09-07** — cengine 0.17.0 — `t < 0` recusado; 2 testes novos

`modules/camera3d/src/Camera.cpp:233`: `const float t = (planeY - perto.y) / dy;` — o `t` nunca é
testado. Se o raio só encontra o plano para trás (clicar acima do horizonte, em perspectiva), a
função devolve `true` com um ponto que está atrás do olho. É exatamente o caso que a documentação
diz tratar ("devolve `false` quando o raio não encontra o plano"), e **não há teste para ele** —
`tests/camera3d/CameraTest.cpp` cobre viewport zerada e câmera na horizontal, não este.

**Solução:** `if (t < 0.0f) return false;` e um teste `MiraAcimaDoHorizonteNaoTemResposta`.

## 2.2 — No polo, a câmera ignora o `yaw` em silêncio

- [x] **RESOLVIDO em 2026-09-07** — cengine 0.17.0 — o polo usa o limite `(cos yaw, 0, -sin yaw)`; 2 testes novos

`Camera.cpp:67-71`: com `pitch = ±pi/2` o produto vetorial degenera e o código cai num `up` fixo
(`-Z`), que **não usa o yaw**. O comentário afirma o contrário ("escolhemos -Z, que é o que faz o
giro continuar valendo no limite"). Resultado: a `pitch = 89.99°` a imagem depende do giro; a
`pitch = 90°` ela salta para uma orientação fixa.

**Solução:** derivar o `up` de referência do próprio yaw (`{sin(yaw), 0, cos(yaw)}` girado 90°) em
vez de uma constante — aí o limite é contínuo. E corrigir o comentário, que hoje promete algo que
o código não faz.

## 2.3 — Falha silenciosa nas guardas de matriz

- [x] **RESOLVIDO em 2026-09-07** — cengine 0.17.0 — entrada degenerada devolve matriz zerada + `degenerada()`; 4 testes novos.
  **Completado numa segunda passada:** a primeira cobriu as duas projecoes e esqueceu o terceiro item do achado. Com
  `distance = 0` o olho fica EM CIMA do alvo, o `normalize` devolvia zero e a matriz de vista saia SINGULAR em silencio.

- `normalize()` (`Camera.cpp:17`) devolve o vetor **zero** quando o comprimento é ~0: a matriz sai
  singular sem ninguém saber.
- `orthographic()` guarda o `aspect` mas **não** o `halfWidth` (`1.0f/0.0f` = inf) nem
  `farPlane == nearPlane`.
- `perspective()` guarda o `aspect` mas não `nearPlane == farPlane` nem `fovY` perto de π.

Ou seja: o módulo tem guarda onde é barato e não tem onde importa. Isso contradiz a doutrina da
casa ("inventar um alvo seria pior do que dizer que não há").

**Solução:** os construtores de projeção devolverem `bool` (ou `std::optional<Mat4>`), como o
`unproject` já faz — ou, se a assinatura tem de ficar, devolver identidade e `LOG`/assert. O
importante é escolher **uma** política e aplicá-la nos cinco lugares.

## 2.4 — `collision2d` responde a mesma pergunta de dois jeitos

- [ ] pendente — **proposta escrita:** `cengine/.ai/task/31-collision2d-a-borda.md`

`modules/collision2d/src/Intersects.cpp`: retângulo×retângulo usa `<` (encostar **não** conta);
círculo×círculo e círculo×retângulo usam `<=` (encostar **conta**). Está documentado, mas é uma
incoerência de verdade: no mesmo jogo, a mesma geometria de borda dá respostas opostas conforme a
forma escolhida. E ela vaza: `camera2d::visible()` (`Viewport.cpp:18`) usa a regra do AABB, então
um retângulo exatamente colado na borda da viewport é **cortado** — a `cullMargin` só esconde
isso.

**Solução:** unificar em `<=` (tocar conta) para as três, e converter o teste de "áreas de
sobreposição" que dependia do `<` em teste explícito de área. Se a assimetria for mesmo desejada,
o nome tem de dizer: `overlaps()` (área > 0) vs `touches()` (área ≥ 0).

## 2.5 — `cengine::audio::Player` obriga todo implementador a lembrar de um `using`

- [ ] pendente — **proposta escrita:** `cengine/.ai/task/32-vocabulario-das-portas.md (secao A)`

`modules/audio/include/cengine/audio/Player.hpp` tem `virtual void play(SoundId)` e um template
`play(Sound)` para enum. Qualquer classe derivada que dê `override` no primeiro **esconde** o
segundo. A prova está no próprio ecossistema: `ForgeAudio.h:71` precisou de
`using cengine::audio::Player::play;` — o remendo já existe, mas ele é obrigação de quem herda, e
esquecê-lo só dá erro no call site do jogo.

**Solução:** tirar o açúcar da classe base e pôr numa função livre:
`template<class S> void play(Player& p, S s)`. Ou marcar o virtual como `protected` e expor um
`play` não-virtual que despacha. Assim não existe caminho de herança que quebre a ergonomia.

## 2.6 — Validação de nulo inconsistente

- [x] **RESOLVIDO em 2026-09-07** — cengine 0.17.0 — 4 guardas de nulo; 6 testes novos

`EngineManager` e `FlowRouter` lançam `invalid_argument` para argumento nulo. `RouterInMemory`
(`RouterInMemory.cpp:7`) e `GameManager` (`GameManager.cpp:13`) **não validam nada** —
`currentState()` faz `*m_currentState` direto. `SceneRepository::getScene`
(`SceneRepository.cpp:18`) não confere se a factory devolveu `nullptr` antes de `*(it->second)`.

**Solução:** mesma regra nos quatro: construtor lança `std::invalid_argument`; `getScene` lança se
a factory devolver nulo (`"Scene factory returned null: " + name`).

## 2.7 — Risco de ciclo de `shared_ptr` (vazamento) no roteamento

- [x] **RESOLVIDO em 2026-09-07** — cengine — o contrato de posse (referencia, nunca shared_ptr) escrito no `FlowRouter.hpp`

O router é `shared_ptr`, ele possui o repositório (`unique_ptr`), o repositório possui as cenas, e
o padrão documentado no `FlowRouter` é a cena falar com um `GameRouter` que guarda um
`shared_ptr<IRouter>`. Se uma cena guardar esse `GameRouter` por valor ou por `shared_ptr`,
fecha-se o ciclo **router → repositório → cena → router**: nada é destruído.

**Solução:** documentar que a cena recebe o `FlowRouter` por **referência** (nunca por
shared_ptr), ou trocar o membro do `FlowRouter` por `std::weak_ptr<IRouter>`/`IRouter&`. Um teste
com `weak_ptr` conferindo que o router morre no fim do jogo fecha o assunto.

## 2.8 — `const` que mente — **metade RETRATADA**

- [x] **RESOLVIDO em 2026-09-07** — cengine — `EngineManager::cleanup()` deixa de ser `const`; o do `FlowRouter` fica, com a razao escrita

> **CORRIGIDO em 2026-09-07.** A solução original era *"tirar o `const` dos
> dois"*. Aplicá-la ao `FlowRouter` **quebraria 13 jogos**, e a medição é
> direta: os estados de fluxo recebem o router como `const GameRouter&` e chamam
> `setNextState` nele.
>
> ```cpp
> // asteroids/src/asteroids/game/state/StateGame.h:30
> void menu(const GameRouter& game) const override;
> ```
>
> Passam o router como `const`: asteroids, breakout, bulwark, counter, cue,
> delve, fold, klondike, mario-bros, starforce, tactics, vigil, zelda.

**O que eu li como descuido é desenho.** Os estados de fluxo são objetos sem
estado, e o `const` no router é o que diz *"você pode pedir uma navegação, não
reconfigurar o roteador"*. O `setNextState() const` é a peça que sustenta isso.

O defeito que sobra é de **documentação**: nada no `FlowRouter.hpp` explica por
que aquele `const` está ali, e é justamente o tipo de `const` que o próximo
leitor "limpa". Corrigir é escrever a razão no cabeçalho, não mudar a
assinatura.

**Fica em pé, e é pequeno:** `EngineManager::cleanup() const` chama
`m_gameManager->cleanup()`, que é não-const, e ninguém no ecossistema chama
`cleanup()` através de uma referência const (os dois chamadores, no 8puzzle, têm
ponteiro não-const). Tirar o `const` ali é seguro. Junto: uma `EngineManager`
movida vira zumbi cujo `cleanup()` dereferencia nulo — e ninguém a move.

## 2.9 — Entrada descartada em silêncio

- [x] **RESOLVIDO em 2026-09-07** — cengine 0.17.0 — `Keyboard::dropped()` / `Mouse::dropped()`; 6 testes novos

`Keyboard::pushKey` e `Mouse::pushClick` descartam quando a fila enche e **não contam nada**. É a
mesma classe de defeito que o casco tratou com `Stats::dropped` no `forgeline`/`forgemesh`
("corpo que some sem erro visível é o pior jeito de errar") — só que aqui é a tecla que some.

**Solução:** `Keyboard::dropped()` / `Mouse::dropped()` acumulados, com teste. Custa um `uint32_t`.

## 2.10 — `SceneStack`: a camada removida ainda recebe o quadro

- [x] **RESOLVIDO em 2026-09-07** — cengine 0.17.0 — `naPilha()` antes de cada entrega; 3 testes novos

`SceneStack.cpp:57` e `:66` fazem `snapshot` do vetor antes de iterar (para permitir push/pop
durante a chamada). O efeito colateral é que uma camada desempilhada no meio do `update()` — que
já recebeu `onExit()` — **ainda recebe `update()` depois**, no mesmo laço.

**Solução:** marcar a entrada como morta em vez de copiar o vetor (`entry.viva = false` no pop; o
laço pula as mortas e a compactação acontece no fim de `update`).

## 2.11 — Duas palavras para a mesma fase

- [ ] pendente — **proposta escrita:** `cengine/.ai/task/32-vocabulario-das-portas.md (secao B)`

`IScene::draw()` e `IGameManager::render()` são a mesma fase do laço; `GameManager::render()` só
chama `scene.draw()`. Num projeto que preza coerência de vocabulário, é um desencontro que todo
consumidor tropeça uma vez.

**Solução:** escolher um nome e depreciar o outro (uma renomeação, sem mudança de comportamento).

## 2.12 — `CMakeLists.txt` da raiz está com o texto corrompido

- [x] **RESOLVIDO em 2026-09-07** — cengine 0.17.0 — UTF-8 sem BOM, conferido por CODEPOINT

O arquivo é UTF-8 **com BOM** e os comentários estão duplo-codificados (`# OpÃ§Ãµes de build`,
`padrÃ£o`). Os outros CMakeLists do repo são UTF-8 sem BOM, corretos.

**Solução:** reescrever o arquivo em UTF-8 sem BOM e adicionar um `.gitattributes`
(`* text=auto eol=lf` + `*.txt working-tree-encoding=UTF-8`).

---

# 3. platform-theforge-common (o casco)

## 3.1 — O casco não é um objeto; é um punhado de globais

- [ ] pendente — **proposta escrita:** `platform-theforge-common/.ai/task/21-o-casco-como-biblioteca.md`

Todo o estado real (`pRenderer`, `pSwapChain`, `gHwnd`, `gCloseRequested`, o quadro do
`forgeframe`, o batcher de sprites, o de linhas, o `forgemesh`) vive em globais de arquivo ou
`inline`. O `TheForgeWindowManager` guarda só `m_desc/m_width/m_height` — **e o construtor já
escreve nos globais** (`TheForgeWindowManager.cpp:344-350`), antes de qualquer `init()`.
Consequências concretas: dois managers no mesmo processo se atropelam; `cleanup()` não zera
`gCloseRequested`, então um segundo `start()` sairia no primeiro quadro; nada disso é testável sem
GPU.

**Solução:** não precisa virar tudo objeto de uma vez. O passo barato e que já paga: **mover a
escrita dos globais do construtor para o `init()`**, zerar tudo o que é de sessão no `cleanup()`,
e adicionar uma guarda de instância única (`assert(gInstancia == nullptr)`) que transforme o
segundo manager em erro alto em vez de comportamento estranho.

## 3.2 — `exit(EXIT_FAILURE)` dentro de uma biblioteca

- [ ] pendente — **proposta escrita:** `platform-theforge-common/.ai/task/21-o-casco-como-biblioteca.md`

`TheForgeWindowManager.cpp` mata o processo em 6 lugares (`init`, `applyPendingResize`).
`initGraphics()` devolve `bool` corretamente — e o chamador faz `exit()` mesmo assim. Isso torna o
casco impossível de usar dentro de teste ou ferramenta, e pula todos os destrutores.

**Solução:** `IWindowManager::init()` ganhar canal de erro (devolver `bool`, ou o casco lançar
`std::runtime_error`) e o `main` decidir. É uma mudança de uma linha por consumidor, e ela pode
nascer opt-in como as outras.

## 3.3 — `acquireNextImage` sem checar o retorno

- [ ] pendente

`TheForgeWindowManager.cpp:553`: o resultado é ignorado e `gFrameImageIndex` vai direto para
`pSwapChain->ppRenderTargets[gFrameImageIndex]`. Em perda de device ou swapchain fora de data, o
The-Forge devolve índice inválido — e isso vira leitura fora do array.

**Solução:** conferir o índice; se inválido, recriar o swapchain (o caminho do
`applyPendingResize` já existe) e pular o quadro.

## 3.4 — A `.props` não lista `ForgeAudio.cpp`

- [x] **RESOLVIDO em 2026-09-07** — casco — `ForgeAudio.cpp` entra num ItemGroup **opt-in**; ver a correcao da solucao abaixo

O arquivo diz de si mesmo: *"Este arquivo diz QUAIS ARQUIVOS o casco tem — e só"*
(`TheForgeCommon.props:43`). O `ItemGroup` lista `TheForgeWindowManager`, `ForgeUi`,
`ForgeSpriteUi`, `ForgeLineUi` — e **esquece `ForgeAudio.cpp`**, que existe e tem 212 linhas. Quem
adotar a props e usar `forgeaudio::AudioPlayer` toma símbolo não resolvido, que é exatamente o
defeito que a task 16 existia para acabar.

**Solução original (ERRADA, e a tentativa é que mostrou):** *"acrescentar a linha"*. Acrescentar
`ForgeAudio.cpp` ao `ItemGroup` incondicional quebra **todos** os consumidores:

```
ForgeAudio.h(7): fatal error C1083: não é possível abrir 'cengine/audio/Player.hpp'
```

Ele é o único `.cpp` do casco que depende de um módulo da cengine — e este arquivo declara, com
todas as letras, que não carrega "nada da cengine". Compilar a unidade obriga quem importa a pôr
`modules\audio\include` no caminho, e nenhum consumidor de hoje o faz.

**Solução aplicada:** um `ItemGroup` com `Condition="'$(TheForgeCommonAudio)' == 'true'"`. Sem a
propriedade, a props é byte por byte a de antes; com ela, o consumidor está dizendo *"eu já linko
a cengine::audio"*. É a mesma regra das portas do `TheForgeWindowDesc`: **nasce desligado**.

Fica também o achado que isso expõe: **a lista de arquivos do casco não é uma lista plana.** Um
`.cpp` daqui pode exigir do consumidor algo que a props se proibiu de fornecer, e a diferença
entre "o casco TEM" e "o casco ENTREGA" é onde a task 09 já tinha tropeçado uma vez.

Continua valendo, e não foi feito: um teste de release que compare o `ItemGroup` com o `ls *.cpp`
da pasta.

## 3.5 — `forgemesh`: vazamento no caminho de "a ponte se desligou"

- [x] **RESOLVIDO em 2026-09-07** — casco — `gAlocado` separado de `gEnabled`; o `exit()` libera o que o `init()` alocou

`ForgeMesh.h`: `init()` aloca `gMalhas`, `gTexturas`, `gFatores` quando `enabled`. Se depois o
`load()` recebe `depthFormat == UNDEFINED`, ele faz `gEnabled = false`. Aí `exit()` começa com
`if (!detalhe::gEnabled) return;` — **e os três blocos nunca são liberados**. É pequeno e acontece
no shutdown, mas é a falha do caminho de falha.

**Solução:** separar "ligado" de "alocado": um `gAlocado` próprio, ou o `exit()` liberar
incondicionalmente o que não for nulo.

## 3.6 — `forgemesh::draw` com handle inválido é mudo

- [x] **RESOLVIDO em 2026-09-07** — casco — handle de malha invalido loga e conta em `dropped`; material invalido loga

`ForgeMesh.h`: `if (h >= gMalhaCount) return;` — sem log, sem `++dropped`. E
`temMaterial = material < gMaterialCount` faz um handle **inválido** cair no material padrão,
indistinguível de "não pedi material". O módulo prega em três comentários que "falhar calado é o
pior jeito de errar" e depois faz exatamente isso nos dois pontos mais fáceis de errar (handle
vindo de um `loadMesh` que falhou).

**Solução:** logar uma vez por handle inválido e contar em `Stats::dropped` — o objeto que sumiu
tem de aparecer no mesmo contador dos que sumiram por lote cheio.

## 3.7 — Três irmãos, três políticas de estouro

- [x] **RESOLVIDO em 2026-09-07** — casco — `forgesprite::Stats` ganha `dropped`/`spriteCapacity`; log uma vez por EXECUCAO nos tres

| | conta `dropped`? | log reseta por quadro? | expõe o teto? |
|---|---|---|---|
| `forgesprite` | **não** (o `Stats` nem tem o campo) | sim (spam a 60fps) | não |
| `forgeline` | sim | sim | sim (`vertexCapacity`) |
| `forgemesh` | sim | **não** (uma vez na vida) | sim (`instanceCapacity`) |

**Solução:** alinhar nos três: `Stats { ..., dropped, capacity }`, log uma vez por *execução* (não
por quadro) e o número observável no `dropped`. O `forgesprite` é o que está mais atrás e é o mais
usado.

## 3.8 — As pontes 2D não têm a guarda de "fora do quadro" que o `forgeframe` inventou

- [x] **RESOLVIDO em 2026-09-07** — casco — guarda de fora-do-quadro nas tres pontes 2D

`forgeframe::cmd()` devolve NULL de propósito, e o cabeçalho explica que é o único jeito de
distinguir carga de quadro. Mas `forgeui::drawText` (`ForgeUi.cpp:116`) usa `gCmd` **sem
checar**, e `forgesprite::drawSpriteRect` divide por `gWidth`/`gHeight` que valem `0.0f` antes do
primeiro `begin()`. Desenhar fora do quadro dá corrupção num caso e `inf`/`NaN` no outro.

**Solução:** as três pontes 2D adotarem a mesma guarda do `flush()` (`gCmd == NULL → return`, com
log uma vez), e `drawSpriteRect` sair cedo se `gWidth <= 0`.

## 3.9 — O teto de ~143 chamadas de texto é consequência do desenho, não da fonte

- [ ] pendente

`forgeui::drawText` chama `forgesprite::flush()` **e** `forgeline::flush()` a cada chamada
(`ForgeUi.cpp:106-107`). Numa tela com 100 textos e sprites intercalados, são até 200 draw calls
só de troca de camada — além do custo do fontstash. O comentário de 20 linhas no header trata o
teto como fato da natureza.

**Solução:** só dar flush se houver algo pendente (`if (forgesprite::pending()) flush()`), que já
derruba o custo de imediato; e, no médio prazo, o texto entrar no mesmo esquema de lote em vez de
ser sempre um passe próprio.

## 3.10 — `forgesprite` lê o tamanho do atlas antes de o atlas existir *(suspeita, verificar)*

- [ ] pendente

`ForgeSpriteUi.cpp:194` faz `gAtlasW = (float)gAtlasTexture->mWidth` dentro do `load()`. Na
sequência de `initGraphics()`, o `waitForAllResourceLoads()` só acontece **depois**
(`TheForgeWindowManager.cpp:498`). Se o `addResource` do The-Forge for assíncrono nesse caminho,
isso é leitura de textura ainda não preenchida — e o sintoma seria UV errada em todo o atlas, que
ninguém suspeitaria do carregador.

**Solução:** mover a leitura das dimensões para depois de um `waitForAllResourceLoads()` explícito
dentro do `init()` do batcher, e verificar `gAtlasTexture != NULL` antes.

## 3.11 — `ForgeAudio`: falha no `init()` deixa o COM inicializado para sempre

- [x] **RESOLVIDO em 2026-09-07** — casco — `CoUninitialize` fora da guarda do `m_impl`; `init()` reentrante

`ForgeAudio.cpp:96-112`: `CoInitializeEx` roda e marca `m_ownsCom = true`. Se `XAudio2Create` ou
`CreateMasteringVoice` falharem, a função devolve `false` com `m_impl == nullptr` — e `shutdown()`
começa com `if (!m_impl) return;`, **então o `CoUninitialize` nunca acontece**. Justo no caminho
que o header descreve como "degradação normal".

**Solução:** o `shutdown()` tratar o COM fora da guarda do `m_impl` (ou os dois caminhos de erro
fazerem o `CoUninitialize` antes do `return false`).

## 3.12 — O modo de conferência não confere mais o que prometia

- [x] **RESOLVIDO em 2026-09-07** — casco — o modo de conferencia sai SEM iluminacao (saida antecipada)

`mesh.frag.fsl:108-110`: no modo `albedo.w == 0` a cor vira `normal*0.5+0.5` — e logo em seguida é
multiplicada por `(direta + ambiente)`. Ou seja, **o instrumento criado para separar "a malha está
certa?" de "a luz está certa?" passou a depender da luz** quando a task 13 entrou. Nos degraus
04/05 estava certo porque não havia luz; hoje não está mais.

**Solução:** no modo de conferência, devolver a cor sem iluminação:
`if (albedo.a == 0) RETURN(float4(normalize(In.Normal)*0.5+0.5, 1))`. É o ramo por pixel que a
task 19 quer matar de qualquer jeito — mas enquanto ele existir, tem de responder a pergunta
certa.

## 3.13 — Tangente ausente não é detectada — **PARCIAL**

- [x] metade feita — a conferência do passo do vértice (`kPassoEsperado`) na carga
- [ ] metade **não implementável como escrita** — **task `platform-theforge-common/.ai/task/22-a-tangente-que-nao-veio.md`**

`ForgeMesh.h` pede `SEMANTIC_TANGENT` sempre. Quando o `.bin` não tem, o
`ResourceLoader` **pula em silêncio** (o `continue` de `ResourceLoader.cpp:1793`).
Hoje é inofensivo por acidente — o mapa de normal padrão é plano, então a
tangente some da conta. Com um normal map de verdade, sai relevo errado.

**O que foi feito:** `loadMesh` confere o passo do vértice contra
`kPassoEsperado` e loga alto quando diverge.

**O que NÃO foi feito, e por quê.** A solução proposta era *"`loadMaterial`
recusar `normalPath` numa malha cuja tangente não veio"*. Ela não cabe:

- `loadMaterial` não sabe com que malha o material será usado — os handles são
  independentes;
- e, decisivo: **o `Geometry` não guarda quais semânticas o arquivo tinha.** A
  lista vive em `GeometryData::ShadowData::pAttributes[]`
  (`IResourceLoader.h:232`), que só existe com `GEOMETRY_LOAD_FLAG_SHADOWED` — a
  flag que o módulo recusa de propósito, porque recusá-la **é o ponto da task
  11**.

A conferência do passo, que eu tratei como se cobrisse isto, cobre outra coisa:
ela pega o layout ter mudado sem o cabeçalho ser relido. O passo sai do layout
PEDIDO, e não do arquivo — o próprio comentário do código diz isso.

Sem gatilho hoje: o único `.bin` com normal map do banco de provas tem tangente,
porque o degrau 07 corrigiu o exportador. A task 22 registra o buraco e as três
saídas possíveis.

## 3.14 — Detalhes menores mas reais

- [x] **RESOLVIDO em 2026-09-07** — casco — comentario orfao, `mStride` explicito, `unload` zera os ponteiros (3 arquivos)

- `ForgeMesh.h`, no comentário do `loadMesh`: cita **`kFormatoDaNormal`**, constante que não
  existe — o nome é `kFormatoEmpacotado`. Comentário que aponta para o nada.
- `layoutDe()` não define `mBindings[0].mStride`, enquanto o irmão `forgesprite` define
  (`ForgeSpriteUi.cpp:146`). Depende do loader deduzir. Torne explícito.
- `forgesprite::unload` remove pipeline/shader/set e **não os zera**; duas chamadas seguidas =
  double free. O `forgemesh` já zera. Alinhar.

---

# 4. diorama

## 4.1 — Os subsistemas do processo morrem antes dos objetos que os usam

- [x] **RESOLVIDO em 2026-09-07** — diorama — a composicao num escopo proprio; destrutores antes do `exitMemAlloc`

`main_theforge.cpp:105-112`: `engine` e `cena` são locais de `main()`. As chamadas
`exitLog(); exitFileSystem(); exitMemAlloc();` estão **antes** do fim do escopo, então os
destrutores de `engine` (que possui o `TheForgeWindowManager` e o `GerenteDeCenaUnica`) e de
`cena` rodam **depois** do `exitMemAlloc()`. Qualquer liberação que passe pelo alocador do
The-Forge nessa hora é uso de subsistema já fechado.

**Solução:** pôr a composição num escopo próprio:

```cpp
{
    diorama::ForgeMalhaScene cena{ forgeui::keyboard() };
    auto engine = ...;
    engine.start();
}          // destrutores aqui
exitLog(); exitFileSystem(); exitMemAlloc();
```

## 4.2 — Os handles da cena são globais de arquivo

- [x] **RESOLVIDO em 2026-09-07** — diorama — os 5 handles viraram membros da cena

`ForgeMalhaScene.cpp:27-37`: `gTexturada`, `gSemTextura`, `gCompleto`, `gSoCor`, `gSoFator` são
globais num namespace anônimo — enquanto todo o resto do estado da cena (`m_angulo`, `m_luz`,
`m_modelo`...) são membros. Não há razão de desenho para a diferença, e ela impede a cena de ser
recriada.

**Solução:** virar membros. São cinco linhas.

## 4.3 — A cena viola o contrato da porta de teclado

- [x] **RESOLVIDO em 2026-09-07** — diorama — um evento por `input()`; a MEDICAO (15 de 15 jogos) dispensou a decisao

`Keyboard.hpp` é explícito: *"A cena consome **no máximo um evento por `input()`** — e esse limite
é semântica, não detalhe"*. `ForgeMalhaScene::input()` (linha 104) drena a fila num laço `for`.
Aqui não faz mal (não há menu), mas é o único consumidor no plano de trabalho e ele contradiz o
contrato — se o comportamento correto para um lab é drenar, então o contrato é que está errado.

**Solução:** decidir. Ou a cena lê um evento por quadro, ou o `Keyboard` documenta que drenar é
legítimo e explica quando (e a doutrina de "dois leitores roubam eventos" em `CenaDoDiorama.h`
precisa ser revista junto).

## 4.4 — O HUD compara números que não são comparáveis

- [x] **RESOLVIDO em 2026-09-07** — diorama — o HUD compara nos eixos do Blender, uma convencao so

`ForgeMalhaScene.cpp:289` imprime `olho: (x,y,z)` — em coordenadas de **mundo** (Y para cima) — ao
lado de `Blender: (6.951, -6.951, 7.883)` — em coordenadas do **Blender** (Z para cima). Com o rig
atual o `olho` vale `(6.951, 7.883, 6.951)`. Os dois estão certos e **parecem** discordar. Num lab
cujo critério de aceite é "colar os números do Blender dá o mesmo enquadramento", esse é o pior
lugar possível para uma leitura ambígua.

**Solução:** imprimir os dois na mesma convenção (converter o `olho` de volta para Blender, ou
rotular `olho (mundo)` / `Blender (Z para cima)` com a conversão ao lado).

## 4.5 — Quarta cópia dos números da referência

- [x] **RESOLVIDO em 2026-09-07** — diorama — o numero da captura e DERIVADO por `mundoParaBlender`, com 2 testes

`(6.951, -6.951, 7.883)` está literal na string do HUD, além de estar no `.txt` da captura, no
`kRigDoOrientacao` e no `RigDoBlenderTest`. A task 05b existiu justamente para matar cópias
divergentes do rig — e deixou esta.

**Solução:** derivar o valor do `kRigDoOrientacao` em runtime (a conversão inversa é a mesma
função), ou tirar da tela e deixar só no teste.

## 4.6 — `kMeiaVolta` vale um quarto de volta

- [x] **RESOLVIDO em 2026-09-07** — diorama — `kMeiaVolta` -> `kDoZeniteParaOChao`; suite 13/13

`RigDoBlender.cpp:9`: `constexpr float kMeiaVolta = pi * 0.5f;`. Meia volta é π. O valor está
certo (é o `pi/2` da conversão zênite→chão) e o **nome está errado** — no arquivo cujo cabeçalho
inteiro é sobre "a conversão que mais parece certa quando está errada".

**Solução:** `kQuartoDeVolta`, ou melhor `kDoZeniteParaOChao`.

## 4.7 — Nada libera malha nem material

- [ ] pendente — **proposta escrita:** `platform-theforge-common/.ai/task/20-liberar-malha-e-material.md (ja existia)`

`ForgeMalhaScene::onExit()` é vazio e o casco não tem `unloadMesh`/`unloadMaterial` (task 20,
ainda não feita). Hoje só machuca no shutdown; no dia em que o lab tiver duas cenas (ou um
reload), vira estouro de `maxMeshes` sem caminho de volta.

**Solução:** é a task 20 e ela já está escrita — vale subir na ordem, porque é a única das seis
dívidas cujo custo cresce com cada degrau novo que carrega asset.
