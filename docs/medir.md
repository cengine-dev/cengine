# Ficha de uso: medir

Quanto tempo cada parte do quadro leva, em qualquer jogo feito com a engine, sem escrever nada nele
(`cengine::core`, sempre ligado).

## Medir um jogo

```bat
set CENGINE_PROFILE=15
Jogo.exe
```

O jogo abre, mede por 15 segundos, escreve `cengine-profile.txt` na pasta em que roda, e fecha. O primeiro segundo fica de
fora, porque é quando tudo se carrega. No PowerShell: `$env:CENGINE_PROFILE = 15`. Apague a variável depois, ou o jogo
continuará fechando sozinho.

Com o casco da The-Forge, o quadro deixa de esperar a tela, e os tempos da placa de vídeo entram na tabela.

```
quadros 5623, em 8.0 s
acima de 16.7 ms: 0

processador, em ms         media     p50     p95     p99    pior   por vez
quadro                     1.423   1.409   1.531   1.761   7.020
  window                   1.320   1.317   1.373   1.656   6.923     1.320
  render                   0.046   0.043   0.057   0.069   3.496     0.046
  update                   0.008   0.000   0.085   0.101   0.341     0.085
outros relogios, em ms
placa                      1.365   1.362   1.390   1.620   2.143
```

## Ler a tabela

| coluna | o que diz |
|---|---|
| `p50` | o quadro comum. É a que se compara |
| `p95`, `p99` | um quadro em 20, e um em 100. Longe do `p50`: há engasgo |
| `por vez` | quanto leva cada vez que o trecho roda. É a certa para o `update`, que não roda em todo quadro |

- **Um quadro a 60 por segundo tem 16,7 ms.** Passe folgado disso na máquina mais fraca que interessa.
- **`window` alto e `placa` alta:** quem demora é a placa, e a `window` só espera por ela. Mexa no que se desenha.
- **`window` baixa e `update` alto:** quem demora são as regras. Dê nome aos trechos, como abaixo.
- **Se o quadro não chega a 1/60 s, o `update` não roda em todos,** e o `p50` dele fica em zero. Olhe o `por vez`.

## Dar nome aos trechos

```cpp
#include <cengine/core/Profiler.hpp>

void Mundo::update(float dt)
{
    const cengine::core::ProfileScope mede{ "inimigos" };      // dura até o fim do bloco
    ...
}
cengine::core::profiler().count("inimigos vivos", vivos);      // uma quantidade por quadro
```

Um trecho dentro de outro aparece dentro dele na tabela. Pode ficar no código para sempre: com a medida desligada, ele custa uma
pergunta a uma variável. Não o ponha dentro de um laço de milhares de voltas.

## Comparar antes e depois

```
node <cengine>/tools/comparar-medidas.js antes.txt depois.txt
```

Ele mostra o que mudou, e sai com erro se algo ficou mais de 10% mais lento (`--limite=5` muda isso). Diferenças abaixo de
0,02 ms são ruído.

**Para a comparação valer:** a mesma cena, a mesma janela, o mesmo lugar, e nada mais pesado aberto. Faça duas medidas do "antes":
a distância entre as duas é o ruído da máquina.

**O costume:** guarde em `medidas/` do jogo um arquivo por cena que importa, e meça de novo ao fim de cada etapa.

## Sem janela

Para regras e colisão, um teste que roda mil passos e divide o tempo diz mais que o quadro. O modelo é o `bench/`. Num jogo que
tem o próprio laço (`EngineManager::hosted`), chame `profiler().start()` e leia `profiler().report()` quando quiser.

Os números de referência da engine estão no [desempenho](desempenho.md).
