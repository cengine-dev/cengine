# audio3d

Gerado por `tools/api.js` da cengine: não edite. Só as assinaturas; o porquê e os casos de borda estão no cabeçalho.

## modules/audio3d/include/cengine/audio3d/Hearing.hpp

Ouvindo daqui, com que volume e de que lado chega um som que esta ali?

```cpp
const Listener jogador{ .position = posicao, .right = { 1, 0, 0 } };
const Heard    h = hear(jogador, { .position = tocha, .range = 6.0f });
tocar(Som::Estalo, h.volume, h.pan);
```

Nao toca nada e nao guarda nada: num som que continua, e so perguntar de novo a cada
quadro. Nao ha eco, parede no meio nem mudanca de tom.

```cpp
/// Quem ouve.
struct Listener {
    Vec3 position = {};
    Vec3 right = { 1.0f, 0.0f, 0.0f }; // o lado direito dele; nao precisa ter tamanho 1
};
struct Source {
    Vec3 position = {};
    float range = 0.0f; // daqui em diante, silencio
    /// Ate aqui, volume cheio.
    float nearRange = 1.0f; // nao `near`: o Windows tem uma macro com esse nome
};
struct Heard {
    float volume = 0.0f; // de 0 a 1
    float pan = 0.0f; // de -1, so a esquerda, a 1, so a direita
};
/// O volume cai do cheio, em `nearRange`, ate zero, em `range`, sem degrau em nenhum dos dois: na metade do caminho sobra um quarto.
Heard hear(const Listener& listener, const Source& source);
```
