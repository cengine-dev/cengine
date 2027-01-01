# collision2d

Gerado por `tools/api.js` da cengine: não edite. Só as assinaturas; o porquê e os casos de borda estão no cabeçalho.

## modules/collision2d/include/cengine/collision2d/Intersects.hpp

cengine::collision2d — DETECCAO de colisao 2D, nada alem disso.

A engine responde uma unica pergunta: "estas duas formas se tocam?". Possuir
entidades, mover, decidir o que a colisao significa, pontuar, tirar vida ou
encerrar a partida continua sendo do jogo (ADR 0001: core minimo, jogo dono
das regras).

O que este modulo deliberadamente NAO sabe:

```cpp
/// Retangulo x retangulo.
bool intersects(const Aabb& a, const Aabb& b);
/// Circulo x circulo.
bool intersects(const Circle& a, const Circle& b);
/// Circulo x retangulo: o circulo alcanca o ponto do retangulo mais proximo do centro dele?
bool intersects(const Circle& circle, const Aabb& box);
/// Simetria — a ordem dos argumentos nao muda a resposta.
bool intersects(const Aabb& box, const Circle& circle);
```

## modules/collision2d/include/cengine/collision2d/Shapes.hpp

```cpp
/// Ponto/vetor 2D.
struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};
/// Retangulo alinhado aos eixos, pelo canto superior esquerdo + tamanho.
struct Aabb {
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
};
struct Circle {
    Vec2 center = {};
    float radius = 0.0f;
};
```
