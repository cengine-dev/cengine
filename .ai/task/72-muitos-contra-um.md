# 72 - Muitos contra um

- **Status:** in-progress, à espera do dono
- **Categoria:** navegação
- **Aberta em:** 2027-01-01
- **Entrega:** 0.49.0
- **Roteiro dos inimigos em grupo:** etapas 1 a 3

O `separate`, o `surround` e o `takeTurns`, com a cena 24 do `diorama`.

| a meta do roteiro | o que deu |
|---|---|
| oito ocupam mais de 180 graus de quem anda | 273, com pilares e um muro no caminho |
| nunca mais de dois armam juntos | 2, e a vez roda entre todos |
| dois que se cruzam num corredor passam | dez contra dez passam por um corredor de 2,4 m |
| vinte corpos em menos de 0,5 ms | 0,03 |

## As decisões

- **Ninguém tem lugar marcado.** A ideia era uma roda de lugares fixos, com regra para não trocar a toda hora. Mirar o meio do
  espaço entre os dois vizinhos resolve sem guardar nada, e ninguém atravessa a roda.
- **O `separate` cuida do cruzamento e da beirada,** como o do `diorama`, que some. A `arena` segue com o dela: trocar muda o
  resultado do robô, e é da etapa 4.
- **O `NavMap::straight`** ficou público: até onde se vai em linha reta. Na divisa exata de duas células ele podia atravessar
  uma parede, e um teste pegou.

## O que se aprendeu

- **Com o alvo parado, o arco engana:** um monte sem regra também o fecha. Só com ele andando a diferença aparece.
- Uma folga para ninguém se mexer por pouco parecia necessária. Medida, não mudou nada, e saiu.
