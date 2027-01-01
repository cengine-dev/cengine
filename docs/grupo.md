# Ficha de uso: inimigos em grupo

Muitos contra um, sem fila e sem massacre. Para ver funcionando: cena 24 do `diorama`, em SHIFT com o 3, e a oitava fase da `arena`.

São três peças, e cada uma se usa sozinha.

| peça | onde mora | o que faz |
|---|---|---|
| `separate` | `collision3d/Crowd.hpp` | quem entrou em quem se afasta |
| `surround` | `navigation3d/Surround.hpp` | cada um vai para um lado do alvo |
| `takeTurns` | `navigation3d/Turns.hpp` | só alguns golpeiam juntos |

**Quanto custam.** As três juntas, com os caminhos e o andar de todos: 0,01 ms com 8 corpos e 0,03 com 20, num lugar de poucos blocos.

## 1. Afastar: `separate`

```cpp
std::vector<Crowded> todos;
for (const Inimigo& i: inimigos)
    todos.push_back({ .feet = i.pes, .radius = 0.4f, .height = 1.8f, .stepHeight = 0.35f, .going = i.andando });
separate(todos, lugar);                        // uma vez por passo, depois de todos andarem
```

Só o `feet` muda: copie-o de volta.

| campo | padrão | o que muda |
|---|---|---|
| `going` | parado | para onde ele quer ir. **Preencha:** sem isso, dois de frente se travam |
| `gives` | 1 | quanto cede. 0: não sai do lugar. Um gigante com 0,2 quase não se mexe |
| `firmness` | 0,5 | quanto do encontro se desfaz por passo. Perto de 1, um monte de gente treme |

Ninguém atravessa parede nem é jogado de uma beirada. Por isso quem está parado numa beirada não abre passagem: se outro quer o mesmo
lugar, o jogo precisa fazê-lo parar, ou ele fica andando contra as costas do primeiro. **O jogador entra na lista também.** Com `gives` 0, os outros é que saem.

## 2. Cercar: `surround`

```cpp
const std::vector<Vec3> lugares = surround(mapa, jogador, pes, { .distance = 1.7f });
const auto mira = inimigo.trajeto.aim(mapa, pes[i], lugares[i]);   // o `Follower` de sempre
```

| número | padrão | o que muda |
|---|---|---|
| `distance` | 1,6 | do alvo a quem espera. Um pouco mais que o alcance do golpe |
| `gap` | 0,9 | o menor espaço entre dois. Quem não cabe espera atrás, numa segunda roda |
| `turn` | 1 radiano | quanto se contorna de uma vez. Mais que isso corta caminho pelo meio |

Cada um mira o meio do espaço entre os dois vizinhos. Não há lugar marcado, e por isso ninguém atravessa a roda para chegar ao
seu. Onde há parede ou buraco, os outros dividem o que sobra.

**Quando o alvo corre mais que eles.** Indo para onde ele está, todos ficam atrás, do mesmo lado. Na `arena`, quem
está longe cerca o lugar onde o alvo estará em 0,8 s, e quem já está na roda cerca o de agora. São duas chamadas, e cada corpo usa a
sua:

```cpp
const auto deAgora = surround(mapa, jogador, pes, { .distance = 2.5f });
const auto deLogo = surround(mapa, jogador + velocidade * 0.8f, pes, { .distance = 2.5f });   // com o `walk`, para não cair na parede
lugar[i] = perto(i) ? deAgora[i] : deLogo[i];
```

Suavize essa velocidade (0,6 s na `arena`): quem luta vai e volta o tempo todo, e sem isso quem vem de longe dá meia-volta a cada troca.
Usar só o de logo faria os da frente fugirem do jogador quando ele avançasse. E correr mais não substitui isto: junta todos atrás dele.

**Cuidado.** Para golpear, o corpo precisa dar um passo à frente: isso é do jogo. Cada tamanho de corpo tem o seu mapa; num grupo
misto, use o do maior.

## 3. A vez: `takeTurns`

```cpp
vezes[i].wants = (perto && descansado) || golpeando;   // um `Turn` por corpo, guardado
takeTurns(vezes, 2, dt);                               // até dois
if (vezes[i].has) ...                                  // este pode começar
```

Vai a quem espera há mais tempo. Quem tem a vez fica com ela até `wants` ser falso.

**Cuidado.** Quem morre no meio do golpe precisa devolver a vez: ponha `wants` em falso, ou tire-o da lista. E quem quer a vez e
não consegue golpear a segura para sempre: dê um prazo.

## Quando não usar

- **Com dois ou três inimigos por vez,** o cerco mal aparece. O `separate` continua valendo.
- **Para quem atira de longe.** O `surround` os traria para perto.

## O que ele não faz

- **Não desvia antes de encostar.** O `separate` só desfaz o encontro.
- **Não decide quem ataca, quando se recua, nem formação de batalha.** É do jogo.
