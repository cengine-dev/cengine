# CEngine

CEngine is a modular, lightweight game engine written in modern C++ as a learning and experimentation project.
It provides a basic architecture for managing game states, scenes, and objects, using patterns like State and Component to separate concerns and encourage scalability.

This project is not intended for production use, but rather serves as a case study in building a game engine from scratch — focusing on scene management, object lifecycle, and rendering loops, with flexibility to evolve into an ECS architecture.

Ideal for exploring concepts such as:

* Scene and state-based design
* Game object hierarchies
* Separation of engine and game logic
* Component-based architecture foundations

Note: CEngine is part of a larger personal project and is under active experimentation.

**Making a game with it?** Start at [AGENTS.md](AGENTS.md): which piece solves what, and the sheet of each one.

## Building

CEngine uses CMake (>= 3.23) and requires a **C++23** compiler. The standard is
propagated automatically via `target_compile_features(... PUBLIC cxx_std_23)`, so
anything linking `cengine::core` / `cengine::routing` does not need to set the
standard by hand.

### Presets

Portable presets (no machine-specific paths) live in `CMakePresets.json`:

| Preset | Purpose |
|--------|---------|
| `debug` | Debug build (Ninja) |
| `release` | Release build (Ninja) |
| `asan` | Debug + AddressSanitizer/UBSan (best on Linux/CI) |

```bash
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

Machine-specific presets (custom compiler paths, e.g. MSYS2/MinGW) belong in an
untracked `CMakeUserPresets.json` (git-ignored).

> **MSYS2/MinGW note:** the `debug`/`release`/`asan` presets use the Ninja
> generator. MSYS2's bundled `ninja` runs commands through `/bin/sh`, which
> mangles native (`C:\...`) compiler paths. On such setups, use a machine preset
> with the `MinGW Makefiles` generator in your `CMakeUserPresets.json` instead
> (or install a native Ninja).

### Modules (opt-in)

`cengine::core` (the game loop + ports) is always built. Optional modules are
gated by CMake options:

| Option | Default | Effect |
|--------|---------|--------|
| `CENGINE_BUILD_ROUTING` | `ON` | Build `cengine::routing` (scene/state routing) |
| `CENGINE_BUILD_COLLISION2D` | `ON` | Build `cengine::collision2d` (2D collision **detection**) |
| `CENGINE_BUILD_INPUT` | `ON` | Build `cengine::input` (keyboard **vocabulary**) |
| `CENGINE_BUILD_AUDIO` | `ON` | Build `cengine::audio` (the `play(id)` **port**; backends live in platforms) |
| `CENGINE_BUILD_CAMERA2D` | `ON` | Build `cengine::camera2d` (world→view **transform** + culling; following stays in the game) |
| `CENGINE_BUILD_ANIM` | `ON` | Build `cengine::anim` (the time-driven **clip machine**; clip selection stays in the game) |
| `CENGINE_BUILD_CAMERA3D` | `ON` | Build `cengine::camera3d` (view/projection matrices + pixel→world; for a first-person view, see [the usage sheet](docs/primeira-pessoa.md)) |
| `CENGINE_BUILD_MATH3D` | `ON` | Build `cengine::math3d` (3D types + object pose; comes along with any 3D module) |
| `CENGINE_BUILD_COLLISION3D` | `ON` | Build `cengine::collision3d` (contacts, raycasts, stairs, ramps and wall sliding in 3D; see [the usage sheet](docs/colisao.md)) |
| `CENGINE_BUILD_SCENE3D` | `ON` | Build `cengine::scene3d` (reads a place from a text file; brings `collision3d` along) |
| `CENGINE_BUILD_AUDIO3D` | `ON` | Build `cengine::audio3d` (how loud, and from which side, a sound arrives) |
| `CENGINE_BUILD_NAVIGATION3D` | `ON` | Build `cengine::navigation3d` (where a body can walk and how to get there, from the collision boxes alone; see the usage sheets for [paths](docs/navegacao.md) and [groups](docs/grupo.md); brings `collision3d` along) |
| `CENGINE_BUILD_PHYSICS3D` | `ON` | Build `cengine::physics3d` (loose rigid bodies: crates that fall, tip and stack; see [the usage sheet](docs/fisica.md); brings `collision3d` along) |
| `CENGINE_BUILD_TESTS` | `ON` | Build the test suite |

A consumer links only what it needs:

```cmake
target_link_libraries(my_game PRIVATE
    cengine::core         # always
    cengine::routing      # optional
    cengine::collision2d  # optional
    cengine::input        # optional
    cengine::audio        # optional
    cengine::camera2d     # optional
    cengine::anim         # optional
    cengine::camera3d     # optional
    cengine::math3d       # optional
    cengine::collision3d  # optional
    cengine::scene3d      # optional
    cengine::audio3d      # optional
    cengine::navigation3d # optional
    cengine::physics3d    # optional
)
```

#### MSBuild

A `.vcxproj` turns modules on by property and imports `cengine.props` before its own
`ItemDefinitionGroup`. Sources, include folders and the modules each one depends on come
from there:

```xml
<PropertyGroup>
  <CengineInput>true</CengineInput>
  <CengineCollision3D>true</CengineCollision3D> <!-- brings math3d along -->
</PropertyGroup>
<Import Project="$(CengineRoot)cengine.props" />
```

### `cengine::input` — the contract, never the capture

`Key`/`KeyEvent` is the vocabulary the *scenes* speak; `Keyboard` is the
mechanism between the platform (which pushes) and the scene (which reads):

```cpp
#include <cengine/input/Keyboard.hpp>

using namespace cengine::input;

// platform (WndProc, terminal, bindings — never the engine's business):
keyboard.pushKey({ Key::Escape });        // an edge: "the player pressed"
keyboard.pushHeldKey(Key::Left, true);    // continuous: "it is down right now"
keyboard.clearHeldKeys();                 // focus lost: the KEYUP never arrives

// scene:
if (keyboard.readKey().key == Key::Escape) { /* at most ONE event per input() */ }
paddle.move(keyboard.heldAxis(Key::Left, Key::Right));
```

The two readings do not substitute for one another. The **edge queue** navigates
menus and types text — and its one-event-per-`input()` cap is *semantics*: it is
what stops a repeated key from walking through three menu items in a single
frame. The **held state** moves things: a ship does not travel on edges, it
travels while the arrow is down, every frame.

### `cengine::audio` — the port, never the speaker

`Player` is the contract the *scenes* speak: *play this sound from the game's
catalog*. The backend (synthesis, voice pools, XAudio2, a device) lives in the
platform and implements the port — the exact same cut as input, in the opposite
direction (there the platform pushes and the scene reads; here the scene asks
and the platform delivers):

```cpp
#include <cengine/audio/Player.hpp>

enum class Sound : uint8_t { Jump, Coin, Stomp };  // the GAME's catalog

// scene (holds a cengine::audio::Player& injected by the composition root):
audio.play(Sound::Coin);   // enum sugar — what crosses the port is the id
```

Mute is normal degradation, not an error: without a sound device, `play()` is a
safe no-op. The engine never knows what a sound *means* or how it is made — the
catalog, the event→sound mapping and the synthesis recipes are all the game's
and the platform's business. The port is deliberately minimal (`play(id)` and
nothing else): its two real consumers (breakout and mario-bros) confirmed
neither volume, priority nor stop was ever needed.

### `cengine::collision2d` — detection, not physics

The module answers exactly one question — *do these two shapes touch?* — over
`Aabb`, `Circle` and the mixed pair:

```cpp
#include <cengine/collision2d/Intersects.hpp>

using namespace cengine::collision2d;

if (intersects(Circle{ shipPos, shipRadius }, Circle{ rockPos, rockRadius }))
{
    // The GAME decides what a hit means: score, lose a life, split the rock,
    // end the run. The engine never owns entities and never resolves anything.
}
```

What the module deliberately does **not** know:

- **the shape of the world.** A wrapping arena (a torus) is *game* policy: the
  consumer computes the shortest delta in its own topology and asks the engine
  with an already-corrected position. A game whose arena does not wrap just asks
  directly.
- **the axis convention.** Y-up or Y-down makes no difference to an overlap.
- **units.** Pixels, cells or arena units are the game's business.

That line — mechanism in the engine, policy in the game — is
[ADR 0002](.ai/decisions/0002-criterio-de-promocao-anti-deposito.md); the module's
test suite carries the two real cases that justified it (Space Invaders' AABB
and Asteroids' circle).

### `cengine::camera2d` — the transform, never the follow

A camera is two halves, and only one of them is the same in every game. The
**transform** (world → view) and the **culling** (is this rectangle worth
drawing?) were identical, line for line, in mario-bros and in the zelda-like —
that half is here:

```cpp
#include <cengine/camera2d/Viewport.hpp>

using namespace cengine::camera2d;

const Viewport vp{ .origin = { camX, camY }, .size = { 320.0f, 180.0f },
                   .cullMargin = 16.0f };

if (visible(vp, tileRect))                    // culling, with a margin so
{                                             // sprites don't pop at the edge
    const Vec2 v = worldToView(vp, { x, y }); // the subtraction
    // the SCENE then scales and letterboxes — that is its business, not the
    // engine's: it is the one that knows the window.
}
```

The other half — **following** (where the origin should be: anchor on the hero,
clamp to the level) — is *feel*, and it diverged in exactly the way that proves
it should not rise: mario scrolls on one axis, the zelda-like on two. It stays
in the games.

### `cengine::anim` — the machine, never the selection

Time-driven sprite clips: a table of clips, a current frame, an accumulator.
Switching clips resets frame *and* time; only multi-frame cycles advance:

```cpp
#include <cengine/anim/Animator.hpp>

enum class Clip : std::uint32_t { Idle, Walk, Attack };  // the GAME's vocabulary

cengine::anim::Animator animator{ {
    { .frameCount = 1 },                              // Idle — a pose
    { .frameCount = 2, .frameTime = 0.12 },           // Walk — a cycle
    { .frameCount = 1 },                              // Attack — a pose
} };

// in the scene's update, from facts the domain already owns:
animator.update(dt, attacking ? Clip::Attack : (moving ? Clip::Walk : Clip::Idle));
drawSprite(regionFor(animator.clipAs<Clip>(), animator.frame(), world.facing()));
```

What stays in the game: **which clip** to play (the selection above), the facing,
and the atlas region table. The engine never knows what `Walk` means or where the
pixels are. A game that animates by domain rule instead of by clock (Space
Invaders steps its aliens on the march tick) simply does not link the module —
that counter-example is why it is opt-in.

### `cengine::math3d` — the pose, never the scene graph

A `Transform` becomes a matrix, and `attach` hangs one object from
another:

```cpp
#include <cengine/math3d/Transform.hpp>

using namespace cengine::math3d;

const Mat4 body  = matrix({ .position = { x, 0.0f, z },
                            .rotation = fromAxisAngle({ 0, 1, 0 }, heading) });
const Mat4 sword = attach(body, { .position = { 0.4f, 1.0f, 0.0f } });
```

Nothing remembers who hangs from whom, and nothing updates on its own: the game
does this multiplication when it wants to.

### `cengine::collision3d` — the answer, never the reaction

Axis-aligned and turned boxes, capsule and ray (a sphere is a capsule of zero length):

```cpp
#include <cengine/collision3d/Contact.hpp>
#include <cengine/collision3d/Slide.hpp>

using namespace cengine::collision3d;

const Capsule body = standing(position, 1.8f, 0.4f);
position = position + slide(body, velocity * dt, walls); // never tunnels

if (const auto hit = contact(body, enemyBody))           // touching counts
{
    position = position + hit->normal * hit->depth;      // who yields is the game's call
}
```

A character with a floor under it uses `walk` instead of `slide`: it falls, lands,
bumps its head, stays firm near a ledge and climbs stairs up to a step height you
choose. Gravity, and what a fall costs, are the
game's.

A fast projectile asks `sweep` instead: where does a moving sphere touch first, looking at the whole step and not just at its end? Both `raycast` and `sweep` also take a list of boxes and answer with the nearest one.

Ramps and crooked walls are turned boxes (`Obb`). `Solids` holds both lists, and every question above takes it.

No mass, no impulses: those are `cengine::physics3d`. How to use each one, with its numbers and its cost: [the usage sheet](docs/colisao.md).

### `cengine::scene3d` — what is there, never what it means

A place written in a text file: materials, objects to draw, boxes, lights and points, each with a
name.

```
scene 1
material stone colorMap=crypt/stone.tex normalMap=crypt/stone_n.tex
object column mesh=column.bin material=stone at=-3,0,-4
box    column min=-3.5,0,-4.5 max=-2.5,1.5,-3.5
light  torch  at=-3,1.85,-4 color=1,0.55,0.15 intensity=14 range=5
point  gate   at=-6,0,-7 yaw=180
```

```cpp
#include <cengine/scene3d/Scene.hpp>

const auto reading = cengine::scene3d::readFile("crypt.scene");
if (!reading)
{
    log(reading.error); // crypt.scene: line 3: missing field 'max'
}
```

Names may repeat, except for materials, and the file order is kept. The game decides that a `gate` lets
enemies in. A mistake in the file is always an error, never half a place.

### `cengine::audio3d` — how it is heard, never how it is played

How loud, and from which side, a sound over there arrives over here.

```cpp
#include <cengine/audio3d/Hearing.hpp>

const cengine::audio3d::Listener hero{ .position = position }; // right is +X unless told otherwise
const auto heard = cengine::audio3d::hear(hero, { .position = torch, .range = 6.0f });
play(Sound::Crackle, heard.volume, heard.pan); // the platform's mixer
```

It keeps no state: ask again each frame for a sound that goes on. No echo, no walls in between, no
pitch shift.

## Usage

CEngine is consumed via CMake's `FetchContent` (this is how the sibling
[8Puzzle](https://github.com/cengine-dev/8puzzle) project uses it):

```cmake
include(FetchContent)

FetchContent_Declare(
  cengine
  GIT_REPOSITORY https://github.com/cengine-dev/cengine.git
  GIT_TAG        main   # pin a tagged release once available
)

# Consumers don't need cengine's own test suite. Turn it off before making the
# dependency available — otherwise cengine fetches GoogleTest at configure time
# (CENGINE_BUILD_TESTS defaults to ON), which is wasteful and fails offline.
set(CENGINE_BUILD_TESTS OFF)
FetchContent_MakeAvailable(cengine)

add_executable(my_game src/main.cpp)
target_link_libraries(my_game PRIVATE
    cengine::core        # game loop + ports (always)
    cengine::routing     # scene/state routing (optional)
)
```

> The `cengine::core` / `cengine::routing` targets require the modular layout on
> `main`. The `0.0.1` tag predates it (single `cengine_lib` target).

### Minimal assembly

The engine is **graphics-agnostic**: you implement the ports (window + scenes)
and the engine drives the loop. A minimal game registers its scene factories in
a repository, hands its ownership to the router (which owns the state machine),
and gives everything to the `EngineManager`:

```cpp
#include <memory>
#include <cengine/core/EngineManager.hpp>
#include <cengine/routing/GameManager.hpp>
#include <cengine/routing/RouterInMemory.hpp>
#include <cengine/routing/SceneRepository.hpp>

using namespace cengine;

int main() {
    // 1. Repository = scene provider: register a factory per state code
    //    (lazy instantiation). You provide MenuScene / GameplayScene : IScene.
    auto repository = std::make_unique<routing::SceneRepository>();
    repository->registerFactory("main_menu", [] { return std::make_unique<MenuScene>(); });
    repository->registerFactory("gameplay",  [] { return std::make_unique<GameplayScene>(); });

    // 2. Router = state machine. It takes OWNERSHIP of the repository and the
    //    initial state (you provide MyState : IState).
    auto router = std::make_shared<routing::RouterInMemory>(
        std::move(repository), std::make_unique<MyState>("main_menu"));
    auto gameManager = std::make_unique<routing::GameManager>(router);

    // 3. Run the loop (you provide MyWindowManager : cengine::core::IWindowManager).
    //    owned() = engine-owned mode: the engine owns the window and the loop.
    auto engine = core::EngineManager::owned(
        std::make_unique<MyWindowManager>(),
        std::move(gameManager));
    engine.start(); // blocks until a scene routes to the exit state
    return 0;
}
```

To navigate, a scene calls `router->requestState(std::make_unique<MyState>("gameplay"))`;
the switch is committed at the end of the frame (`onExit`). Requesting the
*current* state's code is a deliberate reload (the scene is destroyed, recreated
and re-entered). Routing to the `cengine::routing::kExitStateCode` state stops
the loop.

### The frame and time

Each frame runs `input()` → `update(dt)` → `draw()` on the active scene. In
engine-owned mode the window's frame *wraps* the game phases, with a symmetric
begin/end:

```
window.update()   // OS events, frame setup (acquire image, begin command buffer...)
game phases       // onEnter -> input -> update(fixedDt) 0..N -> render -> onExit
window.present()  // close & present the frame (end cmd, submit, queuePresent)
```

`present()` runs after every frame — including the last one, when the game has
just routed to the exit state: what was drawn is presented before `cleanup()`.
Platforms with no present concept (a plain terminal) implement it empty.

The loop uses a **fixed timestep** ("fix your timestep"): frame time is measured
with a monotonic clock and consumed in constant `dt` steps — `update` runs
**0..N times per frame, always with the same `dt`** (default 1/60 s,
configurable in the `owned()`/`hosted()` factories). Put simulation (animations,
timers, physics) in `update(dt)`; never measure time inside a scene.

### Hosted mode (`frame(dt)`)

Some platforms invert control: a framework owns the loop and calls *you* back
each frame (The-Forge's `IApp::Update/Draw`, editors, browsers). For those
hosts, skip `start()` and drive the engine with **`frame(dt)`** — it runs one
complete frame (`onEnter` → `input` → `update(fixedDt)` 0..N times → `render`
→ `onExit`) with the same internal fixed-timestep accumulator, and returns
`false` when the game routed to the exit state:

```cpp
// window, pacing and input pump belong to the HOST — hosted() takes no window.
auto engine = core::EngineManager::hosted(std::move(gameManager));

// inside the host's per-frame callback (dt measured by the host):
if (!engine.frame(core::Seconds{dt})) {
    // stop calling, shut the host down, and call engine.cleanup() on teardown
}
```

`start()` is implemented on top of `frame()`, so the fixed-timestep guarantees
are identical in both modes. The mode is decided at construction: calling
`start()` on a `hosted()` engine throws `std::logic_error`, and neither factory
accepts null collaborators. If the host clamps its own `dt`, the engine's
`maxFrameTime` clamp composes harmlessly on top.

The public headers carry Doxygen comments describing each contract — start from
[`IScene`](core/include/cengine/core/IScene.hpp) and
[`IGameManager`](core/include/cengine/core/IGameManager.hpp).

## Working context (`.ai/`)

The [`.ai/`](.ai/) folder is the starting point for understanding **what is being
worked on and where we are** in the engine's improvement effort. Read it before
making changes:

* [`.ai/task/README.md`](.ai/task/README.md) — the improvement plan: one file per
  task, ordered by recommended development sequence (from the highest-impact
  architectural work down to cleanup), each with problem, steps, and acceptance
  criteria.
* [`.ai/decisions/`](.ai/decisions/) — Architecture Decision Records (ADRs) that
  guide the plan. Start with
  [ADR 0001 — minimal core (loop) + optional modules](.ai/decisions/0001-modular-core-vs-modules.md):
  the core is just the game loop + ports; routing and physics are opt-in modules
  in the same repo.
* [`.ai/build-and-test.md`](.ai/build-and-test.md) — verified build & test
  environment (toolchain, reproducible commands, current status). The test suite
  is the safety net: rebuild and run `ctest` after every task.