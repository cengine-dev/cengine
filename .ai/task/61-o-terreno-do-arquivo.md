# 61 - O terreno do arquivo

- **Status:** done (0.41.0), visto em 2026-12-30
- **Categoria:** etapa 4 do [roteiro do terreno](../roteiro-terreno.md)
- **Aberta em:** 2026-12-30

O `.scene` ganha a linha `terrain`, com uma `row` para cada fileira de alturas, e a `Scene` guarda um terreno. `shape()` dá
o `collision3d::Terrain` para os `Solids`.

- **Um só por arquivo,** porque os `Solids` só têm um. O segundo é erro, e não some calado.
- **Uma fileira por linha,** para o git mostrar que pedaço do morro mudou.
- Uma fileira de outro tamanho, longe do terreno dela ou com um número ruim é erro, com o número da linha.

Quem escreve essas linhas é o exportador do `diorama` (task 38 de lá), e as alturas saem dos vértices da malha que se vê.
