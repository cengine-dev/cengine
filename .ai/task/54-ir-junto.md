# 54 - Ir junto com o chão

- **Status:** done (0.34.0), visto em 2026-12-30
- **Categoria:** etapa 1 do [roteiro do chão que se move](../roteiro-chao-que-se-move.md)
- **Aberta em:** 2026-12-30

Entra o `carry`, na `collision3d`: diz quanto levar um corpo para ele ir junto com o bloco que o apoia.

- **Fora do `walk`**, que não mudou. O robô da `arena` ficou idêntico, bit a bit, em mil partidas por fase.
- **Chama-se antes de os blocos andarem.** Assim a etapa 2 pode responder "não cabe" a tempo de o jogo parar o bloco.
- **Quem diz se o corpo está em cima é o próprio `walk`**, só com aquele bloco no mundo. Uma regra só do que é chão.
- O laço do `slide` virou `slideAmong` (interno), com a escolha do que segura. Os dois usam o mesmo.

## Como se provou

Andar num barco com caixas, degraus e rampas tem de dar o mesmo que andar em terra e somar o que o barco andou: 40
barcos sorteados. E numa esteira com muros sorteados, ninguém entra no que está parado. Sem o `carry`, o corpo cai da
plataforma que vai para o lado e fica no ar na que desce: há um teste para isso.
