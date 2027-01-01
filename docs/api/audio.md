# audio

Gerado por `tools/api.js` da cengine: não edite. Só as assinaturas; o porquê e os casos de borda estão no cabeçalho.

## modules/audio/include/cengine/audio/Player.hpp

A PORTA de audio (task 24): o jogo pede "toque este som"; a plataforma toca.

A cengine nao sabe o que e uma onda quadrada, um device, uma voz ou um mixer —
so o CONTRATO. E o mesmo corte do input (task 20): la o vocabulario (Key +
fila) mora na engine e a CAPTURA (WndProc) na plataforma; aqui o vocabulario
(`play(id)`) mora na engine e a SINTESE/reproducao (XAudio2, pool de vozes)
na plataforma.

A forma veio de DOIS consumidores reais com copias quase identicas —
breakout @ 31dc850 e mario-bros @ 0fab493 (`audio/AudioPlayer.{h,cpp}` em
ambos) — e e deliberadamente MINIMA: `play(id)` e mais nada. Nenhum dos dois
precisou de volume, prioridade, stop ou musica; quando um consumidor real
precisar, a porta cresce com a evidencia (ADR 0002), nao antes.

```cpp
/// O id de um som no CATALOGO DO JOGO.
/// O contrato que as CENAS falam.
class Player {
    /// Toca o som `id` do catalogo do jogo.
    virtual void play(SoundId id) = 0;
    /// Acucar para o enum do JOGO.
    template <typename Sound> requires std::is_enum_v<Sound> void play(const Sound sound);
};
```
