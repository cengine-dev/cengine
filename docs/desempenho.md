# Desempenho: quanto cada coisa custa, e como medir

Um quadro tem **16,7 ms** a 60 por segundo. Tudo aqui foi medido na máquina do dono, com a placa integrada dele (AMD Radeon de
dois núcleos, das mais fracas de hoje), em 1280x720. Os números servem para comparar antes e depois, e não para prometer em
outra máquina.

**A regra:** no fim de cada ciclo se mede de novo. Ficou mais lento, ou se explica por quê, ou se conserta.

## Como medir

| o quê | como | quanto demora |
|---|---|---|
| **qualquer jogo, parte por parte** | `CENGINE_PROFILE=15`, na ficha de [medir](medir.md). É o jeito padrão: os outros são para uma peça só | 15 s |
| o desenho | `medir.bat`, no `diorama`. O resultado fica no `DioramaForge.log`, em `[medida]` | 15 s |
| a colisão e o mapa de caminhos | `cmake -DCENGINE_BUILD_BENCH=ON`, e o `cengine_bench` | 1 min |
| os corpos soltos | o mesmo, e o `cengine_bench_physics` | 1 min |
| as regras da arena | `arena/tools/robo.cpp` | 1 min |

## O desenho (casco 0.55.1)

A cena 9: um chão, a sombra, o halo, e a multidão. Em milissegundos.

| | placa, antes | placa, agora | processador, antes | processador, agora |
|---|---|---|---|---|
| 60 cubos | 1,88 | 1,29 | 0,05 | 0,03 |
| 1000 cubos | 2,05 | 1,44 | 0,34 | 0,14 |
| 4000 cubos | 2,52 | 1,71 | 1,10 | 0,49 |
| 50 pessoas animadas | 1,71 | 1,24 | 0,06 | 0,05 |
| 200 pessoas animadas | 2,47 | 1,85 | 0,20 | 0,15 |
| 500 pessoas animadas | 4,18 | 2,78 | 0,50 | 0,37 |

"Antes" é o casco 0.54.1. O processador soma animar, pedir e gravar. A correção da trava da placa está na conta:
ela custa de 0,16 a 0,55 ms, e a 0.55.0, sem ela, é mais rápida e trava.

### Ao lado da Godot 4.8

A mesma cena: mesma câmera, cubos, boneco, animação, sombra de 2048 e halo. Ela tem dois modos de desenho, o completo
(*Forward+*) e o leve (*Mobile*). Em milissegundos da placa, e do processador só para desenhar:

| | nossa | Godot leve | Godot completa |
|---|---|---|---|
| 60 cubos | 1,29 e 0,03 | **0,94** e 0,07 | 3,17 e 0,08 |
| 1000 cubos | 1,44 e **0,14** | **1,12** e 0,51 | 3,61 e 0,39 |
| 4000 cubos | **1,71** e **0,49** | 2,57 e 1,97 | 4,28 e 1,13 |
| 50 pessoas | 1,24 e **0,04** | **1,00** e 0,12 | 3,33 e 0,15 |
| 200 pessoas | 1,85 e **0,11** | **1,72** e 0,34 | 3,88 e 0,41 |
| 500 pessoas | **2,78** e **0,25** | 3,40 e 0,83 | 4,57 e 0,99 |

**O que isto diz:** nesta cena estamos no nível do modo leve dela, atrás dele com pouca coisa (até 0,35 ms) e à frente com muita gente.
**O que isto não diz:** que a nossa é uma engine melhor. A Godot faz por ponto da tela uma conta de luz mais rica, e muito mais
coisas fora do desenho. A Unity e a Unreal não foram medidas.

## A colisão e os caminhos (cengine 0.48.0)

Com o `Index`, um passo de corpo custa 0,6 µs entre mil blocos e 0,9 entre dez mil. A Jolt, a física usada por jogos grandes,
faz em 1,0 e 1,2 na mesma cena, com regras diferentes de andar. Ela ganha no raio longo: 0,35 µs contra 0,72. Os detalhes estão
na ficha da [colisão](colisao.md).

## Os corpos soltos (cengine 0.50.0)

O pior caso, todos caindo num cercado e se tocando: 100 corpos levam 0,10 ms por passo, 300 levam 0,31, 1000 levam 2,8 e 2000 levam
6,2. Parados, dormem e não custam quase nada. Não foram comparados com a Jolt.

## Os jogos

A arena gasta de 6 a 43 µs por passo nas regras, contra 16.700 do quadro. Quem pesa nela é a placa, com o guerreiro parado no
começo da fase (`arena/medir.bat`), em milissegundos:

| fase | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|
| casco 0.54.1 | 2,21 | 2,43 | 1,75 | 2,40 | 2,97 | 3,33 | 2,54 |
| casco 0.55.1 | 1,48 | 1,99 | 1,17 | 1,77 | 2,63 | 3,01 | 1,79 |
