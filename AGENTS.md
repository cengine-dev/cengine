# Por onde começar

Para quem vai fazer um jogo com a `cengine`, ou mexer nela, sem ler o código. Leia esta página, abra a ficha do que precisa, e
confirme os nomes em `docs/api/`. **Cabeçalho e `.cpp` só se a ficha e a API não responderem,** e aí a ficha tem um buraco: conserte-o.

São dois repositórios, e um produto só:

| | o que é | por onde |
|---|---|---|
| `cengine` | a engine: laço, teclado, colisão, física, caminhos, câmera. Não conhece tela nem placa de vídeo | aqui |
| `platform-theforge-common`, "o casco" | janela, desenho 2D e 3D, animação, som, com o The-Forge. Só Windows | [AGENTS.md dele](https://github.com/cengine-dev/platform-theforge-common/blob/main/AGENTS.md), e `deps/platform-theforge-common/` num jogo |

## Um jogo novo

Na pasta do casco, com o `The-Forge` ao lado:

```sh
node tools/novo-jogo.js ../fuga-da-torre "Fuga da Torre"
```

Sai um jogo pequeno que compila, abre, tem testes e já separa as regras da tela. Comece mudando-o, e não do zero.

## Que peça resolve o quê

"API" é `docs/api/<módulo>.md`. Os do casco ficam no `docs/` dele.

| preciso de | módulo | ler |
|---|---|---|
| o laço do jogo, passo fixo | `core` | API `core` |
| medir o tempo de cada parte | `core` | [medir](docs/medir.md) |
| menus, telas, trocar de cena | `routing` | o `README.md`, e API `routing` |
| teclado, mouse, arrastar | `input` | API `input` |
| andar, cair, escada, rampa, parede | `collision3d` | [colisão](docs/colisao.md), 1 |
| tiro, mira, achar o chão | `collision3d` | [colisão](docs/colisao.md), 3 e 4 |
| elevador, ponte, porta de correr | `collision3d` | [colisão](docs/colisao.md) |
| morro e vale | `collision3d` | [colisão](docs/colisao.md) |
| caixa que cai, tomba, empilha, explode | `physics3d` | [corpos soltos](docs/fisica.md) |
| inimigo que acha o caminho | `navigation3d` | [navegação](docs/navegacao.md) |
| muitos inimigos contra um | `navigation3d` e `collision3d` | [grupo](docs/grupo.md) |
| câmera de cima ou em volta | `camera3d` | API `camera3d`, `Orbit` |
| ver pelos olhos, mouse que olha | `camera3d` e `input` | [primeira pessoa](docs/primeira-pessoa.md) |
| posição, giro, pendurar um no outro | `math3d` | API `math3d` |
| pés na ladeira, perna que alcança | `collision3d` e casco | [pés no chão](docs/pes-no-chao.md) |
| um lugar descrito em arquivo | `scene3d` | API `scene3d` |
| som com distância e lado | `audio3d`, e o casco toca | API `audio3d`, e a `audio` do casco |
| jogo 2D: colisão, câmera, sprite animado, grade | `collision2d`, `camera2d`, `anim`, `grid2d` | o `README.md`, e a API de cada |
| desenhar malha, luz, sombra, texto, sprite | casco | o `AGENTS.md` dele |
| animar um boneco | casco | API `animacao` dele |

**Não existe:** rede, controle de videogame, interface pronta (botão, lista), salvar o jogo, dobradiça e corda. Se o jogo precisar,
diga ao dono antes de improvisar.

## O que vale em toda parte

- **Metros, segundos, quilos e radianos.** Y é para cima. A câmera olha para -Z, e um corpo com giro zero olha para +Z.
- **O passo é fixo,** 1/60 s. As regras andam no `update(dt)`, que roda de zero a várias vezes por quadro. Nada de regra no `render`.
- **Leitura do teclado:** `readKey` uma vez por quadro, no `input`, para o que é um aperto. `isHeld` e `heldAxis`, no `update`,
  para o que se segura.
- **Posição de quem anda é a dos pés.** De um corpo solto, é a do centro. Medida de caixa: `Aabb` tem dois cantos; `Obb` e
  `Shape::box`, **metade** do tamanho.
- **`multiply(a, b)` aplica o `b` primeiro.**
- **A engine responde, e o jogo decide.** Nenhuma peça conhece vida, dano ou vitória, e quase nenhuma guarda estado.
- **`Solids` só aponta** para as listas do jogo: elas têm de continuar vivas, e no mesmo lugar.
- **A ordem de um passo** com tudo ligado: `carry`, `push`, `World::step`, mover os blocos, `walk` de cada um, `separate`.

## Conferir antes de dizer que funciona

1. Regra nova tem teste, sem janela.
2. O jogo compila nos dois: CMake (regras) e `compilar.bat` (o executável).
3. Abrir é com o dono, salvo se ele pedir. Ao terminar, diga o que olhar na tela.
4. O que não carregou não avisa na tela: procure `ERR` no `<Jogo>.log`, ao lado do executável. O casco tem uma ficha só para isso.
5. `CENGINE_PROFILE=15`, e compare com a medida anterior. O que esperar de cada peça: [desempenho](docs/desempenho.md).

## Mexer na própria cengine

- **Construir e testar:** `cmake -S . -B out/b && cmake --build out/b -j 8 && ctest --test-dir out/b -j 8`. Com o MinGW do MSYS2:
  `-G "MinGW Makefiles"`, e `C:\msys64\ucrt64\bin` no `PATH` também para rodar. Sem isso o Windows abre uma janela de erro.
- **O que entra:** mecanismo que sirva a muitos jogos, sem vocabulário de jogo, com números que se ajustam e sem custo para quem não
  usa. A regra inteira é o [ADR 0004](.ai/decisions/0004-evoluir-por-jogo-alvo.md).
- **Peça nova:** nasce EXPERIMENTAL, com testes, uma cena no `diorama`, e uma ficha em `docs/`. Entra na tabela de cima, no
  `README.md`, no `cengine.props` e no `CHANGELOG.md`.
- **Mudou um cabeçalho público:** `node tools/api.js`. A CI recusa a API velha, e link quebrado (`node tools/conferir-docs.js`).
- **Nada de `.cpp` novo em `core/` e `input/`:** os 14 jogos antigos listam os arquivos à mão, e quebrariam. Quem acusa é o
  `test/projeto-antigo.ps1`, do casco. Módulo novo é livre.
- **Versão:** `CMakeLists.txt` e `CHANGELOG.md` sobem juntos.
- **Estilo:** nomes da API em inglês; comentário em português, sem acento no código e com acento nos `.md`. O comentário diz o porquê.
  A primeira frase de um `///` é o que aparece na `docs/api/`: que ela se baste.
- **Publicar** (push e tag) só com o sim do dono. A história e os planos ficam em `.ai/`: não é preciso ler para usar.
