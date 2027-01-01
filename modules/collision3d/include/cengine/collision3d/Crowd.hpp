#pragma once

#include <cengine/collision3d/Shapes.hpp>

#include <span>

// Muita gente no mesmo lugar: quem entrou em quem se afasta.
//
//     std::vector<Crowded> todos;
//     for (const Inimigo& i: inimigos)
//         todos.push_back({ .feet = i.pes, .radius = 0.4f, .height = 1.8f, .stepHeight = 0.35f, .going = i.andando });
//     separate(todos, solidos);                       // uma vez por passo, depois de todos andarem
//     for (std::size_t k = 0; k < inimigos.size(); ++k)
//         inimigos[k].pes = todos[k].feet;
//
// Ela nao desvia ninguem de ninguem: so desfaz o que ja se encostou.

namespace cengine::collision3d {

/// Um corpo em pe, no meio dos outros.
struct Crowded
{
    Vec3  feet = {}; ///< onde ficam os pes. E o unico campo que muda
    float radius = 0.4f;
    float height = 1.8f;
    float stepHeight = 0.35f; ///< o mesmo que se passa ao `walk`
    /// Para onde ele quer ir, de qualquer comprimento. Zero: parado. Com isso, dois que se cruzam num corredor
    /// contornam um ao outro; so afastando, eles se travam.
    Vec3  going = {};
    float gives = 1.0f; ///< quanto cede, perto do outro: 0 nao sai do lugar, e quem encosta nele cede tudo
};

/// Afasta os corpos que estao um dentro do outro, em pe. Quem caiu em cima de outro escorrega para o lado aos poucos.
///
/// Ninguem atravessa parede, e ninguem com chao embaixo e jogado de uma beirada: ali ele nao cede, e os dois continuam
/// encostados.
///
/// `firmness` e a parte do encontro que se desfaz por chamada, de 0 a 1. Perto de 1, um monte de gente treme.
///
/// Custa quase nada para quem esta longe: so se olham os que estao perto em X.
void separate(std::span<Crowded> bodies, const Solids& solids, float firmness = 0.5f);

} // namespace cengine::collision3d
