# 55 - Empurrar e espremer

- **Status:** done (0.35.0), visto em 2026-12-30
- **Categoria:** etapa 2 do [roteiro do chão que se move](../roteiro-chao-que-se-move.md)
- **Aberta em:** 2026-12-30

O `carry` passa a empurrar quem está no caminho de um bloco, e a dizer em `Ride::squeezedBy` quem não tem para onde ir.

- **Passos curtos, de um oitavo do raio.** O roteiro previa empurrar só no sentido em que o bloco anda. Não foi preciso:
  num passo curto o bloco mal entra no corpo, e a saída mais curta é sempre a do lado certo. E assim o corpo contorna
  uma quina, o que o empurrão reto não faria.
- **Uma saída de todos os lados ao mesmo tempo** (`WayOut`). Empurrar de um em um, como o `slide`, fica indo e vindo
  entre a porta e um muro torto, e acusaria espremido quem ainda pode escorregar.
- **A culpa é de quem vem para cima do corpo.** Entre dois blocos, o que está parado ou se afasta não é apontado: senão
  o jogo pararia o bloco errado.
- **Espremido, o jogo decide antes de o bloco andar:** ou o bloco para, ou o corpo sai dali. Andando os dois, o `walk`
  cospe o corpo para qualquer lado, como antes.

## Como se provou

- 150 lugares sorteados, com quatro blocos que andam em cada, lentos e rápidos: ao fim de cada passo o corpo está fora
  de tudo, ou o jogo foi avisado.
- Porta contra parede, de 0,5 a 200 m/s: só espreme quando faltava menos que um passo para não caber.
- Os testes da etapa 1 não mudaram, e passam sobre o código novo.
- Custo, com 30 blocos: 1,2 µs para quem é levado, contra 2,1 do `walk`. Longe de tudo que anda, 0,05 por bloco.
