#include <cengine/navigation3d/NavMap.hpp>

#include <cengine/collision3d/Contact.hpp>
#include <cengine/collision3d/Walk.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

// O mapa num lugar com blocos girados: rampas, e muros na diagonal.

namespace {

using namespace cengine::navigation3d;
using namespace cengine::collision3d;
using namespace cengine::math3d;

constexpr float  kDegree = 0.0174532925f;
constexpr Walker kBody = {};
constexpr Vec3   kUp = { 0.0f, 1.0f, 0.0f };

struct Place
{
    std::vector<Aabb> boxes = { { { -6.0f, -0.3f, -6.0f }, { 6.0f, 0.0f, 6.0f } } };
    std::vector<Obb>  turned;

    [[nodiscard]] Solids solids() const { return { boxes, turned }; }
};

/// Uma tabua que sobe de `foot` para o lado de `yaw` graus: zero e +Z.
Obb ramp(const Vec3& foot, const float slope, const float run, const float width, const float yaw = 0.0f)
{
    const Quat q = fromAxisAngle(kUp, yaw * kDegree) * fromAxisAngle({ 1.0f, 0.0f, 0.0f }, -slope * kDegree);
    return { foot + rotate(q, { 0.0f, -0.25f, run * 0.5f }), { width * 0.5f, 0.25f, run * 0.5f }, q };
}

/// O patamar de 2 m no fundo, e uma rampa ate ele.
Place withRamp(const float slope, const float width = 2.0f)
{
    Place place;
    place.boxes.push_back({ { -6.0f, 0.0f, 3.5f }, { 6.0f, 2.0f, 6.0f } });
    const float run = 2.0f / std::sin(slope * kDegree);
    place.turned.push_back(ramp({ 0.0f, 0.0f, 3.5f - run * std::cos(slope * kDegree) }, slope, run, width));
    return place;
}

float flat(const Vec3& a, const Vec3& b) { return std::hypot(a.x - b.x, a.z - b.z); }

struct Step
{
    Vec3 body;
    bool grounded;
};

Step stepTo(const Vec3& body, const Vec3& goal, const Place& place)
{
    const float left = flat(body, goal);
    const Vec3  way = Vec3{ goal.x - body.x, 0.0f, goal.z - body.z } * (std::min(0.06f, left) / std::max(left, 1e-6f));
    const Walk  w = walk(standing(body, kBody.height, kBody.radius), way - Vec3{ 0.0f, 0.05f, 0.0f }, 1.0f, place.solids(),
                         kBody.stepHeight, kBody.maxSlope);
    return { body + w.displacement, w.grounded };
}

} // namespace

TEST(RampNavTest, ARampaApareceSozinhaEAIngremeNaoLiga)
{
    for (const float slope: { 15.0f, 25.0f, 35.0f, 44.0f, 50.0f, 65.0f })
    {
        const Place  place = withRamp(slope);
        const NavMap map{ place.solids(), kBody };
        const Vec3   from = { 0.0f, 0.0f, -5.5f };
        const Vec3   to = { 3.0f, 2.0f, 5.0f };
        const Path   path = map.path(from, to);
        EXPECT_EQ(path.reaches, slope < 45.0f) << slope;
        if (!path.reaches)
        {
            continue;
        }
        Vec3 body = from;
        for (const Vec3& p: path.points)
        {
            for (int i = 0; i < 400 && flat(body, p) > 0.05f; ++i)
            {
                const Step s = stepTo(body, p, place);
                ASSERT_TRUE(s.grounded) << slope;
                body = s.body;
            }
        }
        EXPECT_LT(length(body - to), 0.1f) << slope;
        EXPECT_LE(path.points.size(), 4u) << slope; // reto pela rampa, sem ziguezague
    }
}

TEST(RampNavTest, ARampaEstreitaNaoServeAoCorpoLargo)
{
    // Entre duas paredes a 1 m uma da outra.
    Place place = withRamp(25.0f, 1.0f);
    place.boxes.push_back({ { -1.0f, 0.0f, -1.0f }, { -0.5f, 4.0f, 3.5f } });
    place.boxes.push_back({ { 0.5f, 0.0f, -1.0f }, { 1.0f, 4.0f, 3.5f } });
    const Vec3 to = { 0.0f, 2.0f, 5.0f };
    EXPECT_TRUE((NavMap{ place.solids(), kBody }.path({ 0.0f, 0.0f, -5.0f }, to).reaches));
    EXPECT_FALSE((NavMap{ place.solids(), { .radius = 0.7f } }.path({ 0.0f, 0.0f, -5.0f }, to).reaches));
}

// Um degrau alto demais, com uma rampa noutro canto. Do pe dele nao se chega a quina de cima, e
// o mapa nao pode dizer que sim so porque os dois estao perto.
TEST(RampNavTest, ComRampaNoLugarODegrauAltoContinuaSemCaminho)
{
    for (float edge = 2.0f; edge < 2.2f; edge += 0.02f) // onde a grade cair
    {
        Place place;
        place.boxes.push_back({ { edge, 0.0f, 2.0f }, { 4.0f, 0.42f, 4.0f } });
        place.turned.push_back(ramp({ -4.0f, 0.0f, -4.0f }, 20.0f, 2.0f, 2.0f));
        const NavMap map{ place.solids(), kBody };
        for (const float out: { 0.0f, 0.05f, 0.1f, 0.15f })
        {
            const float rolled = kBody.radius - std::sqrt(kBody.radius * kBody.radius - out * out);
            const Vec3  to = { edge - out, 0.42f - rolled, 3.0f };
            EXPECT_FALSE(map.path({ 0.0f, 0.0f, 3.0f }, to).reaches) << edge << " " << out;
        }
    }
}

TEST(RampNavTest, MuroNaDiagonalSeContorna)
{
    Place place;
    place.turned.push_back({ { 0.0f, 1.0f, 0.0f }, { 4.0f, 1.0f, 0.1f }, fromAxisAngle(kUp, 45.0f * kDegree) });
    const NavMap map{ place.solids(), kBody };
    const Vec3   from = { -2.0f, 0.0f, -2.0f };
    const Vec3   to = { 2.0f, 0.0f, 2.0f };
    const Path   path = map.path(from, to);
    ASSERT_TRUE(path.reaches);
    float total = 0.0f;
    Vec3  at = from;
    for (const Vec3& p: path.points)
    {
        total += length(p - at);
        at = p;
    }
    // Pela ponta do muro, a 4 m do meio, mais o corpo.
    const float best = 2.0f * std::hypot(std::sqrt(8.0f), 4.4f);
    EXPECT_GT(total, best - 0.3f);
    EXPECT_LT(total, best * 1.08f);

    // Comprido ate as beiradas, ele separa os dois lados.
    place.turned[0].half.x = 12.0f;
    EXPECT_FALSE((NavMap{ place.solids(), kBody }.path(from, to).reaches));
}

// Lugares sorteados, com rampas de toda inclinacao, blocos e muros tortos. O que o mapa diz, o
// corpo faz, e onde o corpo vai, o mapa conhece.
TEST(RampNavTest, OMapaEOCorpoConcordam)
{
    std::mt19937 random(5);
    const auto   between = [&](const float a, const float b) { return std::uniform_real_distribution<float>(a, b)(random); };
    int          trips = 0;
    int          climbs = 0;
    int          lost = 0;
    int          wandered = 0;
    int          unknown = 0;
    int          leaps = 0;
    for (int world = 0; world < 24; ++world)
    {
        Place place;
        for (int i = 0; i < 7; ++i)
        {
            const Vec3 foot = { between(-5.0f, 5.0f), 0.0f, between(-5.0f, 5.0f) };
            place.turned.push_back(ramp(foot, between(8.0f, 60.0f), between(2.0f, 5.0f), between(1.2f, 3.0f), between(0.0f, 360.0f)));
            const Vec3 at = { between(-6.0f, 4.0f), 0.0f, between(-6.0f, 4.0f) };
            place.boxes.push_back({ at, at + Vec3{ between(0.5f, 3.0f), between(0.2f, 1.6f), between(0.5f, 3.0f) } });
        }
        place.turned.push_back({ { between(-4.0f, 4.0f), 0.6f, between(-4.0f, 4.0f) },
                                 { between(1.0f, 3.0f), 0.6f, 0.15f },
                                 fromAxisAngle(kUp, between(0.0f, 3.0f)) });
        const NavMap map{ place.solids(), kBody };
        for (const Spot& s: map.spots())
        {
            const auto invades = [&](const auto& box) {
                const auto touch = contact(standing(s.position, kBody.height, kBody.radius), box);
                return touch && touch->depth > 5e-3f;
            };
            ASSERT_FALSE(std::ranges::any_of(place.boxes, invades) || std::ranges::any_of(place.turned, invades)) << world;
        }

        for (int i = 0; i < 40; ++i)
        {
            const Vec3 from = map.spots()[random() % map.spots().size()].position;
            const Vec3 to = map.spots()[random() % map.spots().size()].position;
            const Path plan = map.path(from, to);
            ASSERT_FALSE(plan.points.empty());
            if (!plan.reaches)
            {
                continue;
            }
            ++trips;
            climbs += std::fabs(from.y - to.y) > 0.4f;
            Vec3 body = from;
            for (const Vec3& p: plan.points)
            {
                for (int n = 0; n < 400 && flat(body, p) > 0.05f; ++n)
                {
                    body = stepTo(body, p, place).body;
                }
            }
            lost += flat(body, to) > 0.05f || std::fabs(body.y - to.y) > 0.4f;
        }

        Vec3     body = map.spots()[random() % map.spots().size()].position;
        uint32_t island = map.spots()[map.nearest(body)].island;
        Vec3     heading = {};
        bool     fell = false;
        for (int i = 0; i < 2000; ++i)
        {
            if (i % 40 == 0)
            {
                const float angle = between(0.0f, 6.28f);
                heading = { std::cos(angle), 0.0f, std::sin(angle) };
            }
            const Step s = stepTo(body, body + heading, place);
            if (!s.grounded && s.body.y < 0.1f)
            {
                heading = -heading; // a beirada do mundo
                continue;
            }
            body = s.body;
            fell = fell || !s.grounded;
            if (!s.grounded)
            {
                continue;
            }
            ++wandered;
            const uint32_t now = map.nearest(body);
            if (now == NavMap::kNone)
            {
                ++unknown;
                continue;
            }
            leaps += !fell && map.spots()[now].island != island;
            island = map.spots()[now].island;
            fell = false;
        }
    }
    EXPECT_GT(trips, 300);
    EXPECT_GT(climbs, 40);
    EXPECT_LE(lost, trips / 200) << "de " << trips;
    EXPECT_LE(unknown, wandered / 200) << "de " << wandered;
    EXPECT_LE(leaps, wandered / 500) << "de " << wandered;
}
