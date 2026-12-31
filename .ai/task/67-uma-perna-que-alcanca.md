# 67 - Uma perna que alcança

- **Status:** done, visto em 2026-12-31 na cena 22 do `diorama`
- **Categoria:** Mecanismo 3D
- **Roteiro:** [pés na ladeira](../roteiro-pes-na-ladeira.md), etapa 2

`bend`, em `math3d/Limb.hpp`: dados o quadril, o joelho, o pé, o ponto e a frente do corpo, os giros da coxa e da canela.

- **Conferido aplicando os giros nos ossos,** e não pelo que a conta diz de si: 20 mil pernas sorteadas chegam a menos de 1 mm,
  sem mudar o tamanho de nenhum osso, e com o joelho para o lado pedido.
- **Quem já está no alvo não se mexe.** É o que garante que, no plano, a correção não muda a animação.
- **Sete defeitos plantados,** e os testes pegam os sete.
- **O joelho anda muito com pouco** quando a perna está quase esticada: 1 mm a menos o leva 2 cm à frente. É da geometria, e a
  etapa 3 precisa contar com isso para o joelho não tremer.
