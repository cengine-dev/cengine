# 52 - O caminho e o arquivo

- **Status:** done (0.33.0), visto em 2026-12-29
- **Categoria:** etapa 3 do [roteiro da rampa](../roteiro-rampa.md)
- **Aberta em:** 2026-12-29

O mapa da navegação usa rampas, e o arquivo de cena leva caixas giradas.

- **Sem bloco girado, o mapa é o de antes.** O robô da `arena` ficou idêntico, bit a bit, em mil partidas por fase.
- **A linha `block`** do arquivo de cena é separada da `box`: `at`, `size` e `rotation`. Os arquivos que existem não
  mudam.
- **Degrau ao lado de rampa só liga com folga, e de meio a meio de célula.** Ali a altura dos pés depende de por onde
  se vem, e um degrau justo às vezes não se sobe.

## O que os lugares sorteados acharam

- **Um corpo parado no ar.** Apoiado na quina de uma caixa reta, com um bloco girado por perto, o `walk` não dava chão e
  não o deixava cair. Defeito da 0.32.0.
- **Uma promessa falsa.** Do pé de um degrau alto demais, o mapa dizia que se chegava ao topo, porque os dois estavam
  perto. O primeiro teste escrito para isto passava também com o defeito: a grade não caía no lugar certo.
- **Lugares de uma célula só,** em quinas de blocos girados. Só respondem por "onde estou" se não houver outro.

## Como se provou

24 lugares sorteados, com 7 rampas de 8 a 60 graus, 7 caixas e um muro torto cada. Tolera-se 1 viagem em 200 que não
chega: em 60 lugares, foi 1 em mais de 1600.

## Quanto custa

Montar o mapa: uns 30 ms a mais por rampa de 3 x 4 m, no corpo pequeno. **Na etapa 4, medir a troca de fase.**
