# Roteiro do som

- **Escrito em:** 2026-12-29
- **Estado:** aprovado em 2026-12-29, com as quatro recomendações do fim
- **Regra que o governa:** [ADR 0004](decisions/0004-evoluir-por-jogo-alvo.md), com a Emenda 1
- **Vale para:** `cengine`, `platform-theforge-common` (o casco), `diorama` e `arena`
- **Vem depois do:** [roteiro do cenário](roteiro-cenario.md), fechado

## O jogo-alvo: a arena que se ouve

Hoje todo som sai do meio e com o mesmo volume, esteja a flecha ao lado ou do outro lado da
muralha. Não há som contínuo nem música. Neste ciclo cada som passa a vir de um lugar, as
tochas estalam, e cada fase tem a sua música.

**É o suficiente quando:**

- de olhos fechados, der para dizer de que lado veio a flecha, e se foi perto ou longe;
- uma tocha crescer ao chegar perto e sumir ao se afastar, sem estalo nem degrau;
- a música de cada fase se repetir sem emenda audível, e trocar junto com o cenário;
- nada continuar tocando no título, na troca de fase ou depois de fechar;
- numa luta cheia, nenhum som contínuo for cortado por um golpe;
- as regras jogarem igual: o robô, bit a bit, nas quatro fases;
- sem placa de som, o jogo seguir mudo, como hoje.

**Não terá:** eco, som abafado por parede, mudança de tom por velocidade, som que vem de
cima ou de trás, voz falada, menu de volume, música que muda com a luta. Pedido fora desta
lista vai para depois.

## O que é da engine e o que é do jogo

A engine responde: **ouvindo daqui, com que volume e de que lado chega um som que está
ali?** É conta pura, testada sem placa de som.

O casco toca: volume, lado, repetir, parar. O jogo decide que som é, onde nasce, até onde se
ouve e que música é de cada fase.

## De onde partimos (`cengine` 0.26.1, casco 0.41.0)

| | situação |
|---|---|
| a porta de áudio da engine | `play(id)` e mais nada, de propósito: nenhum jogo 2D pediu mais |
| o casco | 8 vozes. Quando faltam, a **mais antiga** é cortada |
| os sons da arena | 11, todos gerados por código (`synth`), sem arquivo |
| onde cada coisa aconteceu | os fatos da `Partida` já trazem a posição. Nenhuma regra precisa mudar |
| as tochas | a posição já vem do arquivo da cripta |
| o `diorama` | não tem som nenhum |

## As etapas

| # | etapa | onde | fecha quando |
|---|---|---|---|
| 1 | De onde vem o som (**feita**, 0.27.0) | `cengine` | a conta de volume e lado, com testes |
| 2 | Vozes que obedecem (**feita**, casco 0.42.0) | casco e `diorama` | uma cena nova em que o som dá a volta em quem ouve |
| 3 | A luta no espaço (**feita**, `cengine` 0.27.1) | `arena` | golpe, flecha, fogo e gigante soam onde acontecem |
| 4 | Tochas e música (**feita**) | `arena` | som contínuo que começa, segue e para com a fase |
| 5 | Revisão | todos | API experimental decidida, revisão de saúde repetida |

Cada etapa que mexe na engine ou no casco é uma versão, e a seguinte só começa depois de
conferida **de ouvido**, quando houver o que ouvir.

### 1. De onde vem o som

Um módulo novo, `audio3d`, sobre a `math3d`. Entram quem ouve (posição e o lado direito
dele) e o som (posição e alcance); saem dois números, volume e lado.

- **Quem ouve é o jogador, e não a câmera.** Ela fica a mais de 20 m de altura: medido de lá,
  tudo estaria longe. O **lado** é o da tela: o que está à direita na imagem soa à direita.
- **Perto não estoura, e longe chega a zero** no alcance, sem corte.
- **Um som no próprio jogador sai do meio.** Passar por cima dele não pode pular de lado.
- A porta `Player` dos jogos 2D fica como está: acrescentar algo obrigatório nela quebraria
  quem já a implementa.

### 2. Vozes que obedecem

O `AudioPlayer` do casco ganha tocar com volume e lado, e um som que **se repete** até
alguém pará-lo, com volume e lado que mudam enquanto toca.

- **Uma casa só para o XAudio2.** O `ForgeAudio.cpp` cresce, em vez de nascer um segundo. Os
  jogos antigos o compilam com uma `cengine` antiga: ele não pode exigir o `audio3d`, e recebe
  só números.
- **Som contínuo e música têm vozes próprias.** No rodízio de hoje, o nono golpe calaria a
  música.
- **Faltou voz, cala o mais baixo,** e não o mais antigo.
- **Parar sem estalo:** cortar a onda no meio faz um clique. Todo volume muda aos poucos.

A cena nova do `diorama` mostra um ponto girando em volta de quem ouve, com o volume e o lado
escritos na tela. As treze teclas de cena acabaram: ela precisa de outra.

### 3. A luta no espaço

Trocar os `play` da arena pelos que têm lugar. Alcances por tipo: o gigante se ouve de longe,
a flecha que para, só de perto. Os sons do jogador, o portão, a vitória e a derrota continuam
no meio: são avisos, e não lugares.

**Um golpe nunca fica inaudível se está na tela.** Som que some confunde mais do que ajuda.

### 4. Tochas e música

- **O estalo das tochas** nasce das luzes que já estão no arquivo da cripta.
- **Uma música por fase**, curta e que se repete, gerada por código como os outros sons. Mais
  baixa do que a luta.
- **Uma tecla para calar a música** (M). Quem joga muitas vezes seguidas vai querer.
- **Parar é da fase.** O que toca sai junto com o cenário, como as malhas do
  `PacoteDeRecursos`: esquecer um som não dá erro, ele só continua tocando.

### 5. Revisão

A de sempre. Uma pergunta a mais: **a porta `Player` dos jogos 2D e o `audio3d` devem virar
uma coisa só?**

## O que pode dar errado

- **Eu não ouço.** A conta e as vozes têm teste; se soa bem, só o dono diz. Por isso as etapas
  são pequenas, e a cena do `diorama` escreve na tela o que deveria se ouvir.
- **A música cansar.** Trinta segundos que se repetem por uma hora irritam. Por isso ela é
  baixa, e há a tecla. Se não agradar gerada, o caminho é ler um arquivo gravado, e aí entra
  a licença.
- **Som demais ao mesmo tempo.** Muitas ondas somadas passam do limite e distorcem. A etapa 3
  confere com a luta mais cheia.
- **Trocar de saída de áudio com o jogo aberto,** como tirar o fone. O comportamento atual não
  foi testado: na etapa 2 o dono não tinha fone.

## Decidido pelo dono em 2026-12-29

1. **Quem ouve é o jogador, com os lados da tela.** Recomendo.
2. **Música e estalos gerados por código,** estilo fliperama. Recomendo: combina com os sons
   que já existem, e não há licença para conferir.
3. **A música toca nas quatro fases e no título não.** Recomendo: o silêncio marca a pausa.
4. **Sem menu de volume;** só a tecla que cala a música. Recomendo: menu é outro assunto.
