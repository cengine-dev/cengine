# Roteiro 3D — até a arena

- **Aberto em:** 2026-12-27
- **Regra que o governa:** [ADR 0004](decisions/0004-evoluir-por-jogo-alvo.md)
- **Vale para:** `cengine`, `platform-theforge-common` (o casco) e `diorama`

Este é o roteiro único dos três repositórios. O detalhe de cada task é escrito
**ao chegar nela**, no repositório onde o código vai morar.

## O jogo-alvo: a arena

Uma arena pequena, vista por uma câmera inclinada. Um personagem animado anda,
desvia de obstáculos e enfrenta poucos inimigos. A partida termina em vitória ou
derrota, e dá para jogar de novo.

**É o suficiente quando tiver:**

- um personagem com três animações: parado, andando e atacando;
- um tipo de inimigo, que persegue e ataca;
- paredes e obstáculos que bloqueiam os dois;
- sombra, para ler onde cada corpo pisa;
- um efeito visível quando um golpe acerta;
- placar ou vida na tela, som, vitória, derrota e reinício.

**Não terá:** pulo, terreno com altura, inventário, fases, save ou mais de um tipo
de inimigo. Pedido fora desta lista vai para depois da arena.

## De onde partimos (cengine 0.17.0, casco 0.24.0)

| pronto | onde |
|---|---|
| loop, cenas, teclado, mouse, porta de áudio | `cengine` |
| câmera 3D: vista, projeção, pixel para mundo | `cengine::camera3d` |
| profundidade, malha na GPU, luz direcional e ambiente | casco |
| cor e normal map | casco |
| esqueleto carregado e desenhado, sem deformar a malha | casco |
| texto e sprites por cima da cena 3D | casco |

## Onde está (2026-12-27)

**Fechado.** As seis etapas estão prontas e vistas na tela pelo dono, e a arena está no
repositório `arena`. A revisão saiu na `cengine` 0.19.0 e no casco 0.28.0; o resultado
está no fim do ADR 0004.

## As etapas

| # | etapa | onde | fecha quando, no `diorama` | status |
|---|---|---|---|---|
| 1 | Animação | casco 14 | o modelo toca o clipe deformado na GPU | **done** (2026-12-27) |
| 2 | Mundo 3D | `cengine` | um objeto preso a outro acompanha giro e escala | **done** (2026-12-27) |
| 3 | Colisão 3D | `cengine` | uma cápsula anda e desliza na parede sem atravessar | **done** (2026-12-27) |
| 4 | Recursos | casco 20 | a cena recarrega muitas vezes sem a memória crescer | **done** (2026-12-27) |
| 5 | Visual | casco | sombra, transparência e um efeito de partículas | **done** (2026-12-28) |
| 6 | A arena | repositório novo | a lista do jogo-alvo está cumprida | **done** (2026-12-28) |

### 1. Animação

Fecha os itens 1 a 3 da task 14 do casco e o degrau 09 do `diorama`: carregar
clipes, amostrar e deformar no vertex shader. Um quadro parado tem de bater com o
mesmo quadro no Blender, e dois objetos com o mesmo esqueleto tocam clipes
diferentes ao mesmo tempo.

Acrescenta ao que a task 14 já pedia: a **transição** entre dois clipes, porque a
arena troca de parado para andando. Antes de escrever, verificar o que o sistema
de animação do The-Forge já oferece.

Ao fechar, dispara o degrau 09b do `diorama`: fixar o casco por tag.

### 2. Mundo 3D

Posição, rotação e escala de um objeto, a composição com a do pai e a matriz de
mundo resultante. É matemática pura, testada sem janela.

Precisa resolver antes a parte **1.4 da task 32**: existem dois `Mat4` (o da
`cengine` e o do The-Forge) e nenhuma ponte oficial.

**Fora:** sistema de entidades (ECS) e grafo de cena com atualização automática.

### 3. Colisão 3D

Esfera, caixa alinhada aos eixos, cápsula e raio. Além de detectar, devolve a
normal e a profundidade do contato, que é o necessário para deslizar na parede.

Precisa de uma decisão antes: a **task 31**. No `collision2d`, retângulos que
encostam não colidem e círculos que encostam colidem. O módulo 3D nasceu com
uma regra só: encostar conta.

**Fora:** massa, impulso, empilhamento e caixa rotacionada.

### 4. Recursos

A task 20 do casco: liberar malha e material com a GPU ainda usando quadros
anteriores, sem que um handle antigo desenhe outra coisa.

A **task 17** (matriz por objeto em lote) continua com o gatilho dela: mais de
~50 objetos por quadro, ou `Stats::dropped` diferente de zero. A arena pode nunca
chegar lá.

### 5. Visual

Nesta ordem: sombra da luz direcional, transparência e partículas simples. A
sombra vem primeiro porque é a que ajuda a jogar.

Provavelmente força a **task 15b** (variantes de shader), que espera por
evidência.

**Fora:** PBR, várias luzes com sombra e pós-processamento.

### 6. A arena

Junta tudo num repositório novo. Regra de jogo fica nele. API experimental que
atrapalhar é corrigida na engine, e não contornada no jogo.

Ao fechar: revisar o que a arena usou, tirar a marca de experimental, remover o
que sobrou e responder à pergunta do fim do ADR 0004.

## O que a arena mostrou que falta

Candidatos para o próximo ciclo, e não tarefas abertas:

| item | o que aconteceu |
|---|---|
| retângulo cheio no HUD | cada barra de vida são dois triângulos do `forgeline` |
| os tempos do golpe em dois lugares | estão na regra do jogo e no script dos modelos, e nada avisa se divergirem |
| o conversor de modelos | mora no `diorama`, e a arena precisa dele na pasta ao lado |
| o `.vcxproj` | o da arena é quase uma cópia do `diorama`; é a task 21 do casco |
| luz pontual | a faísca do golpe não ilumina a cena |

## O que esperava a arena

| item | por quê |
|---|---|
| 22a, contato entre círculos | a regra nova dispensaria o segundo jogo, mas é 2D e a arena não usa |
| casco 21, o casco como biblioteca | melhora a base, mas não bloqueia nenhuma etapa |
| `vigil` | pausado por falta de 3D; é o candidato natural a retomar com o que sair daqui |
