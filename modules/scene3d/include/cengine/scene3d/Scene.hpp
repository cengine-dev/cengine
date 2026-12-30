#pragma once

#include <cengine/collision3d/Shapes.hpp>
#include <cengine/math3d/Transform.hpp>

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

// Um lugar descrito num arquivo de texto: o que se ve, onde se bate, o que ilumina e os
// pontos que importam.
//
//     scene 1
//     material pedra colorMap=cripta/pedra.tex normalMap=cripta/pedra_relevo.tex
//     # uma coluna, com a tocha dela
//     object coluna  mesh=coluna.bin material=pedra at=-3,0,-4
//     box    coluna  min=-3.5,0,-4.5 max=-2.5,1.5,-3.5
//     block  rampa   at=0,1,2 size=3,0.5,6 rotation=0.13,0,0,0.991
//     light  tocha   at=-3,1.85,-4 color=1,0.55,0.15 intensity=14 range=5
//     point  portao  at=-6,0,-7 yaw=180
//     # um morro: uma `row` para cada fileira de alturas, de -Z para +Z
//     terrain morro  at=-1,0,-1 cell=1
//     row 0,0.5,0
//     row 0.2,1.5,0.1
//
// O nome vem logo depois do tipo, e **pode se repetir**, menos o de um material: quatro
// portoes sao quatro `point portao`. A engine nao sabe o que ele quer dizer; quem sabe e o jogo.
//
// A ordem do arquivo e a ordem das listas. `#` comenta ate o fim da linha.

namespace cengine::scene3d {

using math3d::Vec3;

/// `material NOME [colorMap=...] [normalMap=...] [tint=r,g,b] [opacity=N]`
struct Material
{
    std::string name;
    std::string colorMap;  ///< vazio: so a cor
    std::string normalMap; ///< vazio: sem relevo
    Vec3        tint = { 1.0f, 1.0f, 1.0f }; ///< multiplica o mapa de cor
    float       opacity = 1.0f; ///< acima de 0, ate 1
};

/// `object NOME mesh=... [material=...] [at=x,y,z] [rotation=x,y,z,w] [scale=x,y,z]`
struct Object
{
    std::string       name;
    std::string       mesh;     ///< como esta no arquivo: quem acha a pasta e o jogo
    std::string       material; ///< o nome de um `material` do arquivo, ou vazio
    math3d::Transform transform = {};
};

/// `box NOME min=x,y,z max=x,y,z`
struct Box
{
    std::string       name;
    collision3d::Aabb bounds = {};
};

/// `block NOME at=x,y,z size=x,y,z [rotation=x,y,z,w]`: uma caixa girada, com `at` no meio dela
struct Block
{
    std::string      name;
    collision3d::Obb shape = {};
};

/// `light NOME at=x,y,z color=r,g,b intensity=N range=N`
struct Light
{
    std::string name;
    Vec3        position = {};
    Vec3        color = {}; ///< pode passar de 1
    float       intensity = 0.0f;
    float       range = 0.0f;
};

/// `point NOME at=x,y,z [yaw=GRAUS]`
struct Point
{
    std::string name;
    Vec3        position = {};
    /// Para onde olha, em **radianos** em volta de Y: zero e +Z. No arquivo, em graus.
    float       yaw = 0.0f;
};

/// `terrain NOME cell=N [at=x,y,z]`, e logo abaixo duas ou mais `row`, todas com a mesma quantidade de
/// alturas, duas ou mais. `at` e o canto de menor X e Z, e o que se soma as alturas. Um so por arquivo.
struct Terrain
{
    std::string        name;
    std::vector<float> heights;
    int                columns = 0;
    int                rows = 0;
    float              cell = 0.0f;
    Vec3               origin = {};

    [[nodiscard]] bool empty() const { return heights.empty(); }
    /// Para os `Solids`. As alturas continuam aqui: ele so vale enquanto este existir, sem mudar.
    [[nodiscard]] collision3d::Terrain shape() const { return { heights, columns, rows, cell, origin }; }
};

struct Scene
{
    std::vector<Material> materials;
    std::vector<Object>   objects;
    std::vector<Box>      boxes;
    std::vector<Block>    blocks;
    std::vector<Light>    lights;
    std::vector<Point>    points;
    Terrain               terrain; ///< vazio, se o arquivo nao tem
};

struct Reading
{
    Scene       scene; ///< vazia quando houve erro: nunca metade de um lugar
    std::string error; ///< vazio quando deu certo; senao, a linha e o que ha nela

    [[nodiscard]] explicit operator bool() const { return error.empty(); }
};

/// Le o texto inteiro, e para no primeiro erro.
///
/// E erro, e nunca um aviso: tipo ou campo desconhecido, campo repetido ou faltando, numero
/// invalido, caixa sem volume, escala zero, `rotation` que nao tenha tamanho 1, dois materiais
/// com o mesmo nome, objeto com um material que nao esta no arquivo, dois terrenos, fileiras de tamanhos
/// diferentes ou longe do terreno delas.
[[nodiscard]] Reading read(std::string_view text);

/// O mesmo, de um arquivo. O erro comeca com o caminho dele.
[[nodiscard]] Reading readFile(const std::filesystem::path& path);

} // namespace cengine::scene3d
