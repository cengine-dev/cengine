#pragma once

#include <cengine/physics3d/World.hpp>

#include <vector>

// Interno: um passo partido em pedacos curtos. Em cada um os corpos andam um pouco, e cada ponto de apoio segura os
// seus com uma mola firme; depois as velocidades se acertam outra vez sem a mola, para ela nao jogar ninguem para
// cima. E o *soft step* do Box2D v3 (Erin Catto, *Solver2D*), em tres dimensoes.

namespace cengine::physics3d {

class World::Solver
{
public:
    Solver(World& world, float dt);
    void run();

private:
    /// O que muda de um pedaco para o outro, junto na memoria.
    struct Moving
    {
        Vec3  velocity = {};
        Vec3  spin = {};
        Vec3  moved = {};  ///< desde o comeco do passo
        Quat  turned = {}; ///< idem
        float inverseMass = 0.0f;
        Vec3  ix = {}, iy = {}, iz = {}; ///< o inverso da inercia, no mundo. Simetrico
        float         calm = 0.0f; ///< a mais no freio, por segundo
        std::uint32_t slot = 0;

        [[nodiscard]] Vec3 resist(const Vec3& v) const { return { dot(ix, v), dot(iy, v), dot(iz, v) }; }
        void hit(const Vec3& impulse, const Vec3& arm)
        {
            velocity = velocity + impulse * inverseMass;
            spin = spin + resist(cross(arm, impulse));
        }
        [[nodiscard]] Vec3 speedAt(const Vec3& arm) const { return velocity + cross(spin, arm); }
    };
    struct Support
    {
        Vec3  armA = {};
        Vec3  armB = {};
        float gap = 0.0f;
        float massNormal = 0.0f;
        float massFriction = 0.0f;
        float approach = 0.0f; ///< antes do passo; negativa: iam um contra o outro
        float most = 0.0f;     ///< o maior impulso do passo
    };
    struct Link
    {
        Moving*                a = nullptr;
        Moving*                b = nullptr; ///< o lugar e um corpo que nada move
        Touch*                 touch = nullptr;
        float                  friction = 0.0f;
        float                  bounce = 0.0f;
        float                  rolling = 0.0f; ///< ja vezes o raio
        float                  massRolling = 0.0f;
        std::array<Support, 4> supports = {};
    };
    struct Shove
    {
        Moving* body = nullptr;
        Vec3    normal = {};
        Vec3    arm = {};
        float   wanted = 0.0f;
        float   mass = 0.0f;
        float   most = 0.0f;
    };
    struct Spring
    {
        float rate, mass, impulse;
    };

    void prepare();
    void prepareShoves();
    void push(float h);
    void solve(float h, bool spring);
    void bounceBack();
    void finish();

    World&              m_world;
    float               m_dt;
    float               m_elapsed = 0.0f; ///< do passo, ja andado
    std::vector<Moving> m_moving;
    std::vector<Link>   m_links;
    std::vector<Shove>  m_shoves;
    Spring              m_spring = {};
};

} // namespace cengine::physics3d
