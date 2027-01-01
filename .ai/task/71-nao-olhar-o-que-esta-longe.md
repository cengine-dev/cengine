# 71 - Não olhar o que está longe

- **Status:** in-progress, à espera do dono
- **Categoria:** desempenho
- **Aberta em:** 2027-01-01
- **Entrega:** 0.48.0

O dono pediu para pôr o desempenho no radar, perto do das engines populares. Mediu-se antes de mexer, com a mesma cena na
[Jolt Physics](https://github.com/jrouwe/JoltPhysics) 5.3, a colisão do Godot e do Horizon. Em microssegundos, um corpo por passo:

| blocos | nós, antes | nós, com `Index` | Jolt |
|---|---|---|---|
| 10 | 0,8 | 0,4 | 0,6 |
| 100 | 6,2 | 0,6 | 1,1 |
| 1.000 | 45 | 0,6 | 1,0 |
| 10.000 | 481 | 0,9 | 1,2 |

Num raio de 30 m entre 10.000 blocos, 0,7 contra 0,35: ela usa as instruções que fazem oito contas de uma vez, e nós não. As distâncias
somadas dos raios saíram iguais às dela, com todos os tamanhos.

**O que a comparação não diz:** a Jolt faz muito mais que isto (corpos que se empurram, juntas, massa), e o andar dela e o
nosso não são a mesma regra.

## O que entrou

- **`Index`:** uma árvore de caixas, opcional. A resposta é igual bit a bit, e é o que o `IndexTest` cobra, em lugares sorteados, na
  origem e a 3 km dela.
- **O `NavMap`** se monta em até oito núcleos. Os mapas das sete fases da `arena`: de 903 para 174 ms.
- **`bench/`:** para medir de novo quando quiser.

## O que se aprendeu

- **As regras da `arena` custam de 6 a 43 us por quadro,** de 16.700. Não há o que ganhar nelas, e a `arena` não usa o `Index`.
- O `refresh` de um pedaço pequeno segue num núcleo só: chamar ajuda demora mais.

## Fica para depois

- Conferir várias caixas por instrução (SIMD). Só vale quando um jogo tiver milhares de raios por quadro.
