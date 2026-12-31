#pragma once

#include <cengine/math3d/Math.hpp>

// Uma perna, ou um braco, que alcanca um ponto: dois ossos e uma dobra no meio. **EXPERIMENTAL**.
//
//     const LimbBend b = bend(quadril, joelho, tornozelo, alvo, frente);
//     // gire a coxa por `b.upper` em volta do quadril, com tudo o que sai dela, e depois
//     // a canela por `b.lower` em volta de onde o joelho foi parar
//
// Quem tem os ossos e o jogo, ou a plataforma: aqui so entram pontos e saem giros.

namespace cengine::math3d {

/// Os giros que levam a ponta ao alvo, no espaco em que os pontos vieram.
struct LimbBend
{
    Quat upper = {};       ///< do osso de cima, em volta da raiz. O de baixo vai junto
    Quat lower = {};       ///< do osso de baixo, **depois** do `upper`, em volta da dobra ja no lugar novo
    Vec3 mid = {};         ///< onde a dobra foi parar
    Vec3 end = {};         ///< onde a ponta foi parar. E o alvo, se ele foi alcancado
    bool reached = false;
};

/// Dobra o membro `root`-`mid`-`end` para a ponta chegar a `target`. Os ossos nao mudam de tamanho.
///
/// `toward` e para que lado a dobra aponta: a frente do corpo, num joelho. Nao precisa ter tamanho 1. Se ele
/// aponta para o proprio alvo, ou e zero, vale o lado em que ela ja esta.
///
/// **Longe demais,** o membro estica na direcao do alvo e para ali. **Perto demais,** dobra ate o limite, que
/// so existe se os dois ossos tem tamanhos diferentes.
///
/// **So conhece este membro.** Um alvo do outro lado do corpo atravessa a outra perna: escolher o alvo e de quem chama.
///
/// Quem ja esta no alvo, com a dobra para o lado certo, nao se mexe: os dois giros sao nulos. Osso sem tamanho
/// tambem nao se mexe, e nao alcanca.
///
/// Perto de esticada, a dobra anda muito com pouco: 1 mm a menos numa perna de 72 cm leva o joelho 2 cm a
/// frente. E da geometria. Quem anima nao deve deixar o membro no limite.
[[nodiscard]] LimbBend bend(const Vec3& root, const Vec3& mid, const Vec3& end, const Vec3& target, const Vec3& toward);

} // namespace cengine::math3d
