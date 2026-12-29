#include <cengine/navigation3d/Follower.hpp>

#include <cengine/collision3d/Walk.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace {

using namespace cengine::navigation3d;
using namespace cengine::collision3d;
using namespace cengine::math3d;

constexpr float kDt = 1.0f / 60.0f;

struct FollowerTest : testing::Test
{
    std::vector<Aabb> boxes = { { { -5.0f, -0.3f, -5.0f }, { 5.0f, 0.0f, 5.0f } },
                                { { -3.0f, 0.0f, -0.5f }, { 2.0f, 1.5f, 0.5f } } };
    NavMap            map{ boxes, {} };
    Follower          follower;
    Vec3              body = { 0.0f, 0.0f, 3.0f };

    /// Um passo de jogo. Falso se nao havia para onde ir.
    bool step(const Vec3& goal)
    {
        follower.tick(kDt);
        const auto aim = follower.aim(map, body, goal);
        if (!aim)
        {
            return false;
        }
        const Vec3  to = { aim->x - body.x, 0.0f, aim->z - body.z };
        const float left = length(to);
        const Vec3  velocity = to * (std::min(3.0f, left / kDt) / left) - Vec3{ 0.0f, 1.0f, 0.0f };
        body = body + walk(standing(body, 1.8f, 0.4f), velocity, kDt, boxes, 0.35f).displacement;
        return true;
    }
};

} // namespace

TEST_F(FollowerTest, AlcancaQuemAnda)
{
    Vec3 goal = { -4.0f, 0.0f, -3.0f };
    int  steps = 0;
    for (; steps < 60 * 20; ++steps)
    {
        goal.x = std::min(4.0f, goal.x + 1.0f * kDt); // foge, mais devagar
        if (!step(goal))
        {
            break;
        }
    }
    EXPECT_LT(steps, 60 * 20);
    EXPECT_LT(length(goal - body), 0.06f);
}

TEST_F(FollowerTest, SoPerguntaDeTemposEmTempos)
{
    const Vec3 behind = { 0.0f, 0.0f, -3.0f };
    ASSERT_TRUE(step(behind));
    const Vec3 corner = follower.path.points.front();
    // O destino muda de lado: ate a proxima pergunta, segue para a mesma quina.
    const Vec3 near = { -1.0f, 0.0f, 3.0f };
    ASSERT_TRUE(step(near));
    EXPECT_EQ(follower.path.points.front().x, corner.x);
    for (float t = 0.0f; t < follower.interval; t += kDt)
    {
        step(near);
    }
    EXPECT_EQ(follower.path.points.size(), 1u);
}

TEST_F(FollowerTest, ParaOMaisPertoQueDa)
{
    boxes.push_back({ { 3.0f, 0.0f, 3.0f }, { 5.0f, 2.0f, 5.0f } });
    map = NavMap{ boxes, {} };
    const Vec3 onTop = { 4.0f, 2.0f, 4.0f }; // alto demais para subir
    int        steps = 0;
    while (steps < 60 * 20 && step(onTop))
    {
        ++steps;
    }
    EXPECT_LT(steps, 60 * 20);
    EXPECT_FALSE(follower.path.reaches);
    EXPECT_LT(std::hypot(body.x - onTop.x, body.z - onTop.z), 1.8f);
}

TEST_F(FollowerTest, NoArContinuaPorOndeIa)
{
    const Vec3 goal = { 0.0f, 0.0f, -3.0f };
    ASSERT_TRUE(step(goal));
    const std::size_t points = follower.path.points.size();
    body.y = 3.0f;
    follower.wait = 0.0f;
    EXPECT_TRUE(follower.aim(map, body, goal));
    EXPECT_EQ(follower.path.points.size(), points);
}
