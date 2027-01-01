# grid2d

Gerado por `tools/api.js` da cengine: não edite. Só as assinaturas; o porquê e os casos de borda estão no cabeçalho.

## modules/grid2d/include/cengine/grid2d/Grid.hpp

cengine::grid2d (task 26): a conversao entre CELULA e PIXEL, nos dois
sentidos.

```cpp
/// Uma grade desenhada em pixels: onde ela comeca, quanto mede cada celula, e quantas cabem.
struct Grid {
    float originX = 0.0f; // canto superior esquerdo, em pixels
    float originY = 0.0f;
    float cellSize = 1.0f; // lado da celula, em pixels
    int cols = 0;
    int rows = 0;
};
/// Retangulo de uma celula, em pixels.
struct Rect {
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
};
/// Celula -> retangulo.
Rect cellRect(const Grid& grid, int col, int row);
/// A celula esta dentro da grade?
bool inside(const Grid& grid, int col, int row);
/// Pixel -> celula.
bool cellAt(const Grid& grid, float x, float y, int& col, int& row);
```
