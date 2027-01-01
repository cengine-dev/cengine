# Roteiro dos inimigos em grupo

- **Escrito em:** 2027-01-01
- **Estado:** aprovado pelo dono em 2027-01-01, com as quatro recomendações. As cinco etapas feitas; a 5 espera o dono ([task 73](task/73-revisao-do-grupo.md))
- **Regra que o governa:** [ADR 0004](decisions/0004-evoluir-por-jogo-alvo.md), com a Emenda 1
- **Vale para:** `cengine`, `diorama` e `arena`. O casco não muda
- **Vem depois do:** [roteiro dos pés na ladeira](roteiro-pes-na-ladeira.md)

## O jogo-alvo: uma luta da arena contra muitos

Oito inimigos de espada ao mesmo tempo, que se espalham em volta do jogador e golpeiam por vez.

**É o suficiente quando:**

- com o jogador andando, oito perseguidores ocuparem mais de 180 graus em volta dele. Hoje são 39;
- nunca mais de dois armarem o golpe juntos, ou o número que a fase disser;
- dois corpos que se cruzam num corredor passarem, sem travar nem tremer, e ninguém ser jogado da beirada;
- vinte corpos custarem menos de 0,5 ms do processador;
- **as sete fases de hoje saírem idênticas no robô, bit a bit,** enquanto não se ligar nada nelas.

**Não terá:** formação de batalha, moral, chefe que dá ordens, inimigos que conversam, nem plano de flanco por salas
diferentes. Pedido fora desta lista vai para depois.

## De onde partimos

Medido com o robô, 200 partidas por linha:

| | dois ou mais perto | o arco que ocupam | dois armando juntos |
|---|---|---|---|
| as sete fases de hoje | de 0,1 a 11,1% do tempo | de 26 a 66 graus | até 0,3% do tempo |
| pátio com 8 de espada, jogador andando | 51,7% | **39 graus** | 2,6% |
| pátio com 8 de espada, jogador parado (só 26 s) | 72,0% | 197 graus | 37,3% |

"Perto" é a menos de 3 m, na mesma altura, sem contar os arqueiros.

- **Nas fases de hoje quase não há grupo.** Entram três por vez, e um costuma ser arqueiro. A ferramenta sozinha mal se
  notaria nelas: para valer a pena, a `arena` precisa de uma luta com mais gente.
- **Com muitos, vêm todos pelo mesmo lado,** em fila. Recuar resolve tudo.
- **Afastar os corpos existe duas vezes,** na `arena` e no `diorama`, com contas diferentes. Só a do `diorama` cuida do cruzamento e da
  beirada.

## O que é da engine e o que é do jogo

- **`cengine`:** afastar os corpos; escolher um lugar livre em volta de um alvo; contar quantos têm a vez.
- **Jogo:** quem ataca, quantos por vez, a que distância se espera, e o que faz quem espera.

## As etapas

| # | etapa | onde | fecha quando |
|---|---|---|---|
| 1 | **feita:** Afastar os corpos | `cengine`, `diorama` | vinte se cruzam na cena 17 sem travar, e a cópia do `diorama` some |
| 2 | **feita:** Um lugar em volta do alvo | `cengine`, `diorama` | oito cercam um alvo que anda, com obstáculos no meio |
| 3 | **feita:** A vez de atacar | `cengine`, `diorama` | nunca passam do limite, e a vez roda entre todos |
| 4 | **feita:** A luta contra muitos | `arena` | a lista do jogo-alvo está cumprida, e o dono jogou |
| 5 | **feita:** Revisão | todos | ficha de uso, experimental decidido, revisão de saúde |

## O que pode dar errado

- **Ficar difícil demais.** Ser cercado é muito pior que ser seguido. O limite de golpes é o que segura, e é jogando que se acerta.
- **Parecer dança.** Quem troca de lugar a toda hora fica girando em volta. O lugar só muda quando o novo for bem melhor.
- **Lugar que não existe.** Parede, buraco e beirada tiram lugares do círculo: quem responde é o mapa da navegação.
- **A separação da `arena`** só troca para a nova na etapa 4, porque muda o resultado do robô.

## Decidido pelo dono (2027-01-01)

As quatro como recomendadas.

1. **Uma fase nova, ou mais inimigos numa que existe?** Recomendo uma oitava fase pequena, com porta no pátio. As sete ficam
   com a dificuldade que você já aprovou.
2. **Ligar o cerco nas fases de hoje?** Recomendo que não, por enquanto: quase não há grupo nelas, e a dificuldade mudaria.
3. **Quantos golpeiam por vez?** Recomendo começar com dois.
4. **Quem espera faz o quê?** Recomendo que ande devagar em volta, de frente para você. Parado, parece boneco desligado.
