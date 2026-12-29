# 41 - O arquivo de cena

- **Status:** done (0.26.0), em uso no `diorama` e na arena; experimental até a 0.26.1
- **Categoria:** Mecanismo 3D — etapa 1 do [roteiro do cenário](../roteiro-cenario.md)
- **Aberta em:** 2026-12-28

## O problema

As fases da arena são caixas escritas em C++. Do Blender só chegam malhas: posição, colisão
e luz se perdem no caminho.

## O que entrou

O módulo `cengine::scene3d`: `read` e `readFile` levam um texto a uma `Scene`, com
materiais, objetos, caixas, luzes e pontos.

## Decisões

- **O formato é nosso, um item por linha.** Quatro tipos de linha não pagam uma biblioteca
  de JSON, e assim o git mostra o que mudou.
- **As palavras do arquivo são em inglês,** como a API. Os nomes são de quem escreve.
- **Todo engano é erro, com a linha.** Um campo com nome errado que fosse ignorado viraria
  uma fase torta e nenhum aviso.
- **Com erro, a cena volta vazia.** Metade de um lugar parece um lugar.
- **O nome pode se repetir,** menos o de um material, e a ordem é a do arquivo.
- **A caixa é a `Aabb` da `collision3d`.** Uma terceira caixa seria mais uma conversão em
  todo jogo. O preço: quem só desenha traz a colisão junto.
- **O material também está no arquivo.** Senão o jogo teria uma tabela em C++ de nome para
  textura, e trocar a pedra pediria recompilar.
- **A primeira linha diz a versão.** Se o formato mudar, um arquivo antigo é recusado, e não
  mal lido.

## O que o leitor não confere

Se a malha existe e se o visual bate com a caixa: ele não vê as malhas. É da ferramenta que
exporta (etapa 2) e dos testes da arena (etapa 4).
