# Roteiro do chão que se move

- **Escrito em:** 2026-12-30
- **Estado:** fechado em 2026-12-30 (cengine 0.34.0 a 0.37.0)
- **Regra que o governa:** [ADR 0004](decisions/0004-evoluir-por-jogo-alvo.md), com a Emenda 1
- **Vale para:** `cengine`, `diorama` e `arena`
- **Vem depois do:** [roteiro da rampa](roteiro-rampa.md), fechado

## O jogo-alvo: a arena, com uma sexta fase num fosso

**O fosso:** dois lados separados por um buraco de 2 m de fundo. Uma ponte liga os dois, e **recolhe para dentro da
parede** quando alguém pisa numa placa no chão. Quem estiver em cima dela cai. A regra da queda já existe: ela fere só o
inimigo. Do fundo sai-se por uma escada ou por um elevador, e a saída fica atrás de uma porta que se abre no fim.

**É o suficiente quando:**

- quem está parado num elevador ou numa plataforma for junto, sem tremer, escorregar nem ficar no ar;
- quem anda em cima dela andar como no chão, somado ao que ela anda;
- uma porta que fecha empurrar quem está no caminho, e nunca atravessá-lo;
- quem não tem para onde ir for **esmagado**: a engine avisa, e o jogo decide o que acontece;
- com a ponte recolhida, os inimigos derem a volta, e com ela de volta, passarem por cima;
- a troca do caminho não der tranco na tela;
- **as cinco fases de hoje saírem idênticas no robô, bit a bit.**

**Não terá:** bloco que gira enquanto anda, corda, corrente, objeto empurrado pelo jogador, física de pilha, inimigo que
chama ou espera o elevador. Pedido fora desta lista vai para depois.

## O que é da engine e o que é do jogo

A engine responde: **estes blocos andaram isto; onde fica cada corpo, e quem ficou espremido?** E: **este pedaço do
mundo mudou; por onde se anda agora?**

Quando a ponte recolhe, a que velocidade, quem aciona e quanto dói são do jogo.

**O casco não deve mudar.** Ele já desenha qualquer objeto em qualquer lugar, a cada quadro.

## De onde partimos (`cengine` 0.33.1, casco 0.47.1)

O mundo da engine é parado: nenhuma pergunta sabe que um bloco andou. Medido num rascunho fora do repositório, com o
`walk` de hoje, um corpo de 1,8 m e 60 passos por segundo:

| o bloco | o que acontece hoje |
|---|---|
| sobe, a 2 e a 8 m/s | funciona: o corpo vai junto, com erro zero |
| desce a 2 m/s | o corpo fica até 8 cm no ar, em 55 de 60 passos |
| desce a 8 m/s | o corpo fica até 1,5 m para trás |
| vai para o lado a 2 m/s | sai de baixo do corpo, que cai |
| porta contra a parede | **atravessa o corpo**, que acaba dentro dela, sem aviso |
| teto que desce | o corpo é cuspido para o lado, 1,1 m de uma vez |

E o caminho: o `NavMap` é montado uma vez e não muda. Refazer o da ladeira leva cerca de 250 ms, ou 15 quadros parados.
Montar só um pedaço de 5 por 5 m levou 1,4 ms no rascunho, e cerca de 7 ms com um bloco girado no meio. Um quadro tem
16,7 ms.

## As etapas

| # | etapa | onde | fecha quando |
|---|---|---|---|
| 1 | Ir junto (**feita**, 0.34.0) | `cengine`, `diorama` | elevador e plataforma levam o corpo, parado e andando (cena 19, nova) |
| 2 | Empurrar e esmagar (**feita**, 0.35.0) | `cengine`, `diorama` | a porta empurra, e quem não tem saída é avisado (cena 19) |
| 3 | O caminho que muda (**feita**, 0.36.0) | `cengine`, `diorama` | perseguidores mudam de rota quando a ponte some, sem tranco (cena 17) |
| 4 | O fosso (**feita**) | `arena` | a lista do jogo-alvo está cumprida |
| 5 | Revisão (**feita**, 0.37.0) | todos | experimental decidido, fichas de uso, revisão de saúde |

### 1. Ir junto

- Quem chama diz quanto cada bloco andou neste passo. A engine acha quem está em cima e o leva.
- Quem não tem bloco que anda não paga nada nem muda uma linha.
- Os encontros são o perigo: descer rápido, passar de uma plataforma a outra, a plataforma que leva o corpo contra uma
  parede parada, a rampa que anda.
- A cena 19: um elevador, uma plataforma que vai e volta, e você andando em cima. Tudo já se movendo ao abrir.

**Como se confere:** andar numa plataforma tem de dar o mesmo que andar no chão parado e somar o que ela andou.
Plataformas, velocidades e corpos sorteados.

### 2. Empurrar e esmagar

**A etapa difícil.** O bloco que anda empurra **no sentido em que anda**, e não pela saída mais curta, que é o que hoje
põe o corpo do outro lado da porta.

- Empurrado contra algo parado, o corpo desliza para o lado, se couber.
- Se não couber, a resposta diz que ele está espremido, e por qual bloco. O jogo escolhe: parar o bloco, ferir ou matar.
- A cena 19 ganha uma porta e um teto que desce, e mostra na tela quando você está espremido.

**Como se confere:** portas sorteadas, lentas e rápidas. O corpo nunca acaba do outro lado, e ou está livre ou está
avisado como espremido.

### 3. O caminho que muda

- O mapa aprende a refazer **só o pedaço** em volta do que mudou.
- A régua é forte e simples: depois de refazer o pedaço, o mapa tem de ser **igual ao montado do zero**, lugar por lugar.
- Refaz-se quando o bloco sai e quando chega, e não a cada passo. Enquanto ele anda, por ali não se passa.
- A cena 17 ganha uma ponte que some e volta, com os vinte perseguidores.

### 4. O fosso

- Primeiro as regras aceitam blocos que se movem, sem fase nova: o robô tem de sair idêntico.
- Depois a fase, gerada por script no Blender. Você não precisa abrir o Blender.
- O pátio ganha a porta que leva direto a ela.
- A dificuldade se acerta com o robô, e depois com você jogando.

### 5. Revisão

A de sempre. A ficha da colisão e a da navegação ganham a parte do que se move.

## O que pode dar errado

- **Mudar o que já funciona.** O `walk` sustenta tudo. O levar e o empurrar ficam fora dele, se der, e o robô roda em
  toda mudança.
- **A ordem das coisas no passo.** Bloco, corpo e tiro andam um de cada vez, e a ordem errada dá um quadro de atraso, que
  se vê como tremor. A ordem certa fica escrita na ficha.
- **Tremer só na tela.** A conta pode estar certa e o desenho, atrasado. Por isso quem confere é a cena, com você em cima.
- **O pedaço do mapa custar caro.** Perto de rampa íngreme montar é mais lento. Se passar de 4 ms, divide-se o trabalho
  em vários quadros, ou guardam-se prontas as duas versões do pedaço.
- **O inimigo parado na beira** quando a ponte some no meio do caminho dele. Testa-se com vinte, e não com um: foi a
  lição da navegação.

## Decidido pelo dono em 2026-12-30

1. **Só blocos que andam, sem girar.** Elevador, porta de correr, ponte que recolhe e prensa são todos assim. Porta de
   dobradiça e ponte levadiça que tomba pedem levar o corpo em curva. Recomendo só os que andam, agora.
2. **Quem é esmagado.** A engine só avisa. Na `arena`, recomendo que a ponte e a porta **parem** ao encontrar alguém sem
   saída, em vez de matar: morrer para uma porta parece defeito. Uma prensa que fere pode vir como armadilha depois.
3. **Inimigo e elevador.** Recomendo que eles **não o usem de propósito**: vão pela escada. Chamar e esperar é decisão de
   inteligência, e cabe no ciclo dos inimigos em grupo. Se estiverem em cima quando ele anda, vão junto.
4. **Uma fase nova, a sexta,** acionada por **placa no chão**, sem tecla nova. Recomendo assim: as cinco são a régua do
   ciclo, e a placa funciona também para os inimigos, que podem pisar nela sem querer.
