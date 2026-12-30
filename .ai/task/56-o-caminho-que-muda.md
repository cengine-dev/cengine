# 56 - O caminho que muda

- **Status:** done (0.36.0), visto em 2026-12-30
- **Categoria:** etapa 3 do [roteiro do chão que se move](../roteiro-chao-que-se-move.md)
- **Aberta em:** 2026-12-30

Entra o `NavMap::refresh`: o mundo mudou num pedaço, e só ele se refaz.

- **A régua é a igualdade.** Depois de refazer, o mapa tem os mesmos lugares, números, ligações e ilhas do montado do
  zero, e dá os mesmos caminhos. Os dois passam pelo mesmo código: montar do zero é refazer tudo.
- **Quanto refazer sai do que cada conta olha:** achar um lugar olha a um raio e uma célula, e ligar dois olha a um raio
  e três e meia. Estreitar qualquer um dos dois quebra o teste.
- **Quem anda fica fora do mapa.** Refaz-se quando a ponte sai e quando chega, e não a cada passo.
- **O `Follower` não mudou.** Ele pergunta de novo cinco vezes por segundo, e isso basta. Quem já está na ponte sai do
  mapa, e continua por onde ia.

## Quanto custa

Um pedaço de 4 por 2 m, nas fases da `arena`, para um tamanho de corpo:

| lugar | em média | no pior ponto |
|---|---|---|
| pátio, cripta e muralha | 0,7 a 0,9 ms | 1,4 ms |
| torre, junto das escadas | 2 ms | 5,4 ms |
| ladeira, junto das rampas | 10 ms | 27 ms |

Montar tudo leva de 12 ms, no pátio, a uns 250, na ladeira. **Junto de rampa íngreme ainda não cabe num quadro.** O fosso não tem rampa. Se um
jogo pedir, há duas saídas, as do roteiro: dividir em quadros, ou guardar prontos os dois mapas.
