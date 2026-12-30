# 60 - O caminho no terreno

- **Status:** done (0.40.0), visto em 2026-12-30
- **Categoria:** etapa 3 do [roteiro do terreno](../roteiro-terreno.md)
- **Aberta em:** 2026-12-30

O `NavMap` passa a saber do `Terrain`. Quem diz onde se passa continua sendo o `walk`. No terreno aberto, onde nada em
volta passa de 45 graus, a resposta sai direto das alturas.

## Quanto custa montar, em 40 x 40 m

| | casas de 1 m | casas de 0,5 m |
|---|---|---|
| morro aberto | 112 ms | 210 ms |
| com um paredão atravessado | 165 ms | 306 ms |
| com 40 pedras | 345 ms | 622 ms |

**A meta era 150 ms, e só o morro aberto com casas de 1 m a cumpre.** Refazer um pedaço de 4 x 2 m leva menos de 2 ms num
lugar desse tamanho.

## O que não deu certo

**Andar só a ida.** Se ela foi livre, a volta também seria, e o mapa sairia 30% mais barato. Em 49 de 129.806 ligações não é:
na volta o corpo perde o apoio numa aresta. Ficou a volta andada.

## Os encaixes

Entre uma parede e uma face íngreme o corpo fica apoiado nas duas, acima do chão. O mapa achava que dali não se saía, porque
perguntava ao `walk` sem o peso do corpo, e com ele até 10 cm acima do apoio: uma queda comprida para no último passo livre.
Agora ele o assenta em passos curtos, e o `path` procura a saída mais perto.

- Em 30 terrenos de puro ruído, os lugares sem ligação caíram de 786 para 357, e os que prendiam o corpo, de 326 para 155.
  Parte deles é topo de bloco. No morro da cena 17, de 1.938 perseguidores soltos em todo lugar, nenhum ficou preso.
- De onde só se sai caindo, e não se volta, o mapa continua sem saída, como do topo de um bloco.
- Uma passagem mais estreita que o corpo, em que ele se espreme, pode ficar fora do mapa. Erra para o lado seguro.

## Como se provou

Morros sorteados, com paredões, blocos e tábuas: o corpo segue o caminho e chega, e onde ele anda o mapa conhece. O pedaço
refeito é igual ao mapa do zero. As seis fases da `arena` dão os mesmos números de antes.
