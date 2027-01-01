# 75 - A medida de todo jogo

- **Status:** in-progress, à espera do dono
- **Aberta em:** 2027-01-01
- **Entrega:** 0.50.0, e casco 0.56.0
- **Ficha:** [medir](../../docs/medir.md)

Cada jogo media do seu jeito: o `medir.bat` do `diorama`, o da `arena`, o robô. Agora `CENGINE_PROFILE=15` mede qualquer um, sem uma
linha nele, porque quem mede é o laço da engine. O casco soma a placa.

O `medir.bat` dos dois continua: eles montam a cena a medir, o que a variável não faz.

**O corpo do `Profiler` é um `.inl`,** incluído pelo `EngineManager.cpp`. Como `.cpp` próprio ele quebrava os 14 jogos antigos, e quem
acusou foi o `projeto-antigo.ps1`.

**Erro achado no jogo gerado pelo `modelo/`:** o casco perguntava no construtor se havia medição, antes de ela começar, e o quadro
esperava a tela. Na `arena` não se viu, porque lá a espera já estava desligada por outro motivo.
