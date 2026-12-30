# Roteiro da rampa e da parede inclinada

- **Escrito em:** 2026-12-29
- **Estado:** fechado em 2026-12-30. Aprovado pelo dono em 2026-12-29, com as quatro recomendações
- **Regra que o governa:** [ADR 0004](decisions/0004-evoluir-por-jogo-alvo.md), com a Emenda 1
- **Vale para:** `cengine`, `diorama` e `arena`
- **Vem depois do:** [roteiro da navegação](roteiro-navegacao.md), fechado

## O jogo-alvo: a arena, com uma quinta fase numa ladeira

**A ladeira:** uma encosta com um platô no alto. Sobe-se por uma rampa larga no meio, entre muros na diagonal. Os
inimigos descem ao encontro do jogador, e o **gigante** espera em cima. Ele nunca coube nas escadas da torre: aqui ele
sobe e desce atrás de você pela primeira vez.

**É o suficiente quando:**

- um corpo subir, descer e atravessar a rampa andando, sem tremer, sem flutuar e sem escorregar parado;
- uma ladeira íngreme demais não se subir;
- o corpo deslizar por um muro na diagonal como desliza hoje por um reto;
- flecha e bola de fogo baterem na rampa e no muro torto onde eles estão de fato;
- os inimigos acharem o caminho pela rampa, sem ninguém a declarar;
- um bloco girado no Blender virar uma colisão girada;
- **as quatro fases de hoje saírem idênticas no robô, bit a bit.**

**Não terá:** terreno com malha qualquer, superfície curva, escorregar como jogada, objeto que rola, bloco que se move,
pés que se ajustam à ladeira (o corpo fica em pé, reto). Pedido fora desta lista vai para depois.

## O que é da engine e o que é do jogo

A engine responde: **dado este corpo e estes blocos, retos ou girados, onde ele para?** Onde há rampa e quem sobe por
ela são do jogo.

**O casco não deve mudar.** Ele já desenha qualquer objeto girado.

## De onde partimos (`cengine` 0.30.0, casco 0.47.1)

A única forma sólida é a `Aabb`, uma caixa **sempre alinhada ao mapa**. Tudo se apoia nela:

| peça | depende da caixa reta? |
|---|---|
| `contact`, `raycast`, `sweep` | só na forma. Olhando de dentro do bloco girado, ele é uma caixa reta, e a conta é a mesma |
| `slide` | não: só pergunta ao `contact` |
| `walk` | **muito.** Para ele, chão é o topo de uma caixa, com uma altura só. Numa rampa a altura muda a cada ponto |
| `NavMap` | em parte. Quem decide é o `walk`, mas ele procura os pisos pelos topos das caixas |
| `scene3d` | o arquivo só descreve caixa reta |
| regras da arena | guardam uma lista de caixas, em cerca de dez lugares |

**Já se experimentou, num rascunho fora do repositório:** a conta de hoje, vista de dentro do bloco girado. Em 20 mil
blocos sorteados, dos 6.981 que tocavam o corpo, o empurrão soltou todos. Cada pergunta custou 74 ns, contra 27 da caixa
reta.

## As etapas

| # | etapa | onde | fecha quando |
|---|---|---|---|
| 1 | O bloco girado (**feita**, 0.31.0) | `cengine`, `diorama` | tiros batem e corpos deslizam em blocos tortos (cena 18, nova) |
| 2 | Andar na rampa (**feita**, 0.32.0) | `cengine`, `diorama` | sobe e desce sem tremer, e não sobe a íngreme (cena 18) |
| 3 | O caminho e o arquivo (**feita**, 0.33.0) | `cengine`, `diorama` | vinte perseguidores numa ladeira, num lugar vindo do Blender |
| 4 | A ladeira (**feita**) | `arena` | a lista do jogo-alvo está cumprida |
| 5 | Revisão (**feita**, 0.33.1) | todos | experimental decidido, ficha da colisão, revisão de saúde |

### Antes de tudo: o pátio com várias portas

Ideia do dono, para testar mais rápido. O pátio passa a dar acesso direto às outras fases, uma porta para cada: a
cripta, a muralha, a torre e, quando existir, a ladeira. Ninguém precisa mais vencer três fases para conferir a quarta.
É só da `arena`, e as regras de luta não mudam: o robô tem de sair idêntico.

### 1. O bloco girado

- Uma forma nova, `Obb`: centro, tamanho e giro. **A `Aabb` continua**, e quem só tem caixa reta não paga nada nem muda
  uma linha.
- As perguntas passam a aceitar as duas listas juntas, as retas e as giradas.
- A cena 18: muros na diagonal, blocos tombados e as bolas da cena de tiros.

**Como se confere:** blocos sorteados em giros sorteados. Uma caixa reta, dada como `Obb` com giro zero ou de 90 graus,
tem de responder como a `Aabb`. E girar o mundo inteiro tem de girar a resposta junto.

### 2. Andar na rampa

**A etapa difícil.** O `walk` passa a achar o chão embaixo do corpo em cada ponto.

- Um limite de inclinação, em graus, por corpo. Até ele, é chão. Acima, é parede, e quem cai nela escorrega.
- Parado na rampa, o corpo fica parado.
- Descendo, acompanha o chão em vez de sair aos pulinhos.
- Os encontros são o perigo: pé e topo da rampa, rampa com degrau, rampa contra parede, duas rampas em V.

**Como se confere:** rampas sorteadas, com o corpo andando em todas as direções: nunca dentro de um bloco, nunca no ar
sobre uma rampa que se pode andar, e a altura sem salto maior que o esperado. **O robô da arena roda em toda mudança do
`walk`:** qualquer diferença nas quatro fases é defeito.

### 3. O caminho e o arquivo

- O `NavMap` acha os pisos inclinados. As ligações já são perguntadas ao `walk`.
- O arquivo de cena ganha o giro do bloco, e o script do Blender passa a escrevê-lo.
- A cena 17 ganha uma ladeira, com os perseguidores dos dois tamanhos.

### 4. A ladeira

- Primeiro as regras aceitam blocos girados, sem fase nova: o robô tem de sair idêntico.
- Depois a fase, gerada por script no Blender, como a cripta. Você não precisa abrir o Blender.
- O golpe de quem está mais alto na rampa, a mira dos tiros e a câmera se conferem com o robô e jogando.

### 5. Revisão

A de sempre, com a **ficha de uso da colisão**: a peça mais usada da engine, e ainda sem ficha.

## O que pode dar errado

- **Mudar o que já funciona.** O `walk` sustenta tudo. Por isso a régua é idêntico, e não parecido, e a caixa reta segue
  pelo caminho de hoje.
- **O corpo tremer** no pé ou no topo da rampa. É onde os jogos costumam errar, e os testes de altura miram ali.
- **Pés que flutuam.** Numa ladeira forte, um corpo reto fica com um pé no ar. Se incomodar, a rampa da fase fica mais
  suave. Ajustar os pés é outro ciclo.
- **Montar o mapa mais devagar.** Hoje são de 12 a 39 ms por fase, ao abrir o jogo. Mede-se na etapa 3.

## Decidido pelo dono em 2026-12-29

1. **Só blocos girados, e não terreno.** Com blocos se fazem rampa, telhado, muro na diagonal e ponte inclinada. Terreno
   com morros pede outra forma e outra conta. Recomendo só os blocos, agora.
2. **A velocidade na rampa.** Recomendo que, visto de cima, o corpo ande igual no plano e na ladeira, como já é na
   escada. É simples e previsível. Subir mais devagar fica como escolha de cada jogo.
3. **O limite de inclinação.** Recomendo 45 graus de padrão, que cada jogo muda. Acima disso, parede.
4. **Uma fase nova na arena, a quinta,** em vez de mudar uma antiga. Recomendo assim: as quatro são a régua do ciclo.
