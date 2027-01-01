# Roteiro dos pés na ladeira

- **Escrito em:** 2026-12-31
- **Estado:** fechado em 2027-01-01 (`cengine` 0.47.0, casco 0.54.1)
- **Regra que o governa:** [ADR 0004](decisions/0004-evoluir-por-jogo-alvo.md), com a Emenda 1
- **Vale para:** `cengine`, casco, `diorama` e `arena`
- **Vem depois do:** [roteiro da primeira pessoa](roteiro-primeira-pessoa.md), fechado

## O jogo-alvo: a arena, com os pés de todos no chão

O guerreiro e os inimigos pisam onde há chão: na ladeira, na escada, no morro e no plano. As regras não mudam.

**É o suficiente quando:**

- parado em qualquer lugar da ladeira, da escada ou do vale, nenhum pé flutuar nem entrar no chão mais de 2 cm;
- andando, o pé que apoia tocar o chão, e o que avança passar por cima dele;
- o corpo baixar o bastante para o pé de baixo alcançar, sem tranco;
- o golpe, o fogo e a flecha saírem de onde saem hoje, na mesma hora;
- no plano, a correção não mudar nada: a pose ser a da animação;
- vinte corpos em volta custarem menos de 0,3 ms do processador;
- **as sete fases saírem idênticas no robô, bit a bit.**

**Não terá:** pulo, corrida, pé preso ao lugar enquanto o corpo passa por cima, mão que segura objeto, braços na primeira
pessoa, corpo mole ao cair. Pedido fora desta lista vai para depois. A conta da perna serve a braços, mas só entra o que a
`arena` usar.

## O que é da engine, do casco e do jogo

- **`cengine`:** a conta que dobra um membro de dois ossos até um ponto; onde está o chão de cada pé; quanto o corpo baixa.
  Nada disso precisa de janela.
- **Casco:** dizer onde estão os ossos depois da animação, e aplicar neles os giros.
- **Jogo:** quais ossos são a perna, e quando a correção vale. Quem está no ar ou caído fica sem ela.

## De onde partimos (`cengine` 0.43.1, casco 0.52.1)

| | situação |
|---|---|
| o boneco | **não tem joelho nem pé.** São sete ossos, e cada perna é um só, do quadril ao chão |
| o andar | as pernas duras abrem 35 graus para cada lado. Nas pontas do passo os dois pés estão a 14 cm do chão, **mesmo no plano** |
| parado, de lado na rampa de 20 graus | um pé fica 9 cm mais alto que o outro devia estar |
| no meio do passo, subindo a mesma rampa | a diferença entre os pés chega a 33 cm |
| o `walk` | na rampa, o corpo já fica um pouco acima dela: 3 cm a 20 graus, 17 a 45 |
| achar o chão | o `raycast` já responde, com a inclinação, em caixa, rampa e terreno |
| mexer num osso depois da animação | o casco já faz com o tronco (`twistLayer`). Falta fazer com qualquer osso |
| dobrar uma perna | a The-Forge traz a conta pronta (`TwoBonesIK`). Ninguém aqui a usou |

## As etapas

| # | etapa | onde | fecha quando |
|---|---|---|---|
| 1 | **feita:** Joelhos e pés | `diorama`, `arena` | os quatro bonecos andam dobrando os joelhos, e o robô sai idêntico |
| 2 | **feita:** Uma perna que alcança | `cengine`, casco, `diorama` | na cena nova, o pé segue um ponto que se move |
| 3 | **feita:** Os pés acham o chão | `cengine`, `diorama` | na mesma cena, parado e andando em rampa, escada e morro |
| 4 | **feita:** Todos com os pés no chão | `arena` | a lista do jogo-alvo está cumprida |
| 5 | **feita:** Revisão | todos | experimental decidido, ficha de uso, revisão de saúde |

### 1. Joelhos e pés

- Cada perna passa a ter coxa, canela e pé: o boneco vai de sete para onze ossos. Os nomes de tronco e braços ficam, porque
  o jogo os procura.
- As pernas do andar são refeitas, com o joelho dobrando no passo. Os braços, o tronco e os tempos de golpe não mudam.
- Tudo por script, como hoje. O boneco nasce num lugar só (`diorama/tools/boneco_de_caixas.py`) e vale para os quatro modelos.
- **É a etapa que mais muda o que se vê,** e a única em que o plano muda. Por isso vem sozinha, antes de qualquer correção.

### 2. Uma perna que alcança

- A conta recebe quadril, joelho, pé, o ponto e para que lado o joelho aponta, e devolve os giros da coxa e da canela.
- Ponto longe demais: a perna estica e para, sem estalar. Ponto perto demais: dobra até o limite.
- O casco aplica os giros depois da animação, do golpe em camada e do tronco virado.

**Como se confere:** pontos sorteados têm de ser alcançados a menos de 1 mm, sem mudar o tamanho de nenhum osso e com o joelho
sempre para a frente. A conta da The-Forge serve de segunda opinião.

### 3. Os pés acham o chão

- Embaixo de cada pé procura-se o chão, só até onde a perna alcança. Beirada e buraco não puxam a perna.
- A altura que o pé tem **na animação** se soma à do chão. Assim quem apoia toca, e quem avança passa por cima.
- O corpo baixa pelo pé mais fundo, e o pé se inclina com a rampa.
- Num degrau o chão salta: a correção acompanha depressa, mas não na hora, como o `stepLag`.

### 4. Todos com os pés no chão

- O guerreiro, os inimigos, os arqueiros e o gigante, que é 1,7 vez maior.
- No ar e caído, a correção some aos poucos.
- O elevador e os blocos do fosso também são chão, e se movem.

### 5. Revisão

A de sempre. Os pés ganham ficha de uso.

## O que pode dar errado

- **O andar novo ficar feio.** Um boneco de caixas com joelho mostra a emenda ao dobrar. É você olhando que decide, na etapa 1.
- **Pé que treme.** Na quina de um degrau ou na emenda do terreno, o chão muda de altura de um quadro para o outro. É o risco
  principal da etapa 3.
- **A correção brigar com o golpe.** O golpe também mexe as pernas. Se atrapalhar, ela perde força durante ele.
- **O pé escorregar.** Ele toca o chão na altura certa, mas pode deslizar para a frente ou para trás. Já acontece hoje, e
  prender o pé ao lugar é outro ciclo.
- **De cima se notar pouco.** O ganho maior é pelos olhos do guerreiro, perto dos inimigos.
- **A trava da placa** segue em aberto, no casco 50. Este ciclo não mexe no passe de sombra, e não a resolve.

## Decidido pelo dono em 2026-12-31

1. **Dar joelhos e pés aos bonecos.** Sem joelho não há o que dobrar. A outra saída é encurtar e esticar a perna inteira: menos
   trabalho, mas só serve a boneco de caixas, e não a um personagem de verdade. Recomendo os joelhos.
2. **A conta da perna na `cengine`, e não a pronta da The-Forge.** A pronta funciona, mas prende a ferramenta a ela, só se
   testa com o motor de animação junto e refaz o esqueleto inteiro a cada perna. A nossa é pequena. Recomendo a nossa, com a
   pronta como segunda opinião nos testes.
3. **Refazer só as pernas do andar.** Os braços, o tronco e o golpe ficam como você já aprovou. Recomendo assim. A outra saída é
   refazer a animação toda.
4. **Todos os corpos ganham a correção, e não só o guerreiro.** Pelos olhos dele, quem se vê são os outros. Recomendo todos.
