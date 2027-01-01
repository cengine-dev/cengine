cmake_minimum_required(VERSION 3.23)

project(cengine VERSION 0.49.1 LANGUAGES CXX)

# Define padrão do projeto
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Só ao compilar a própria engine: os avisos de quem a consome são dele.
if(PROJECT_IS_TOP_LEVEL AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra)
endif()

# Habilita testes
enable_testing()

# -------------------------------------------------------------
# Opções de build (módulos opt-in — ver ADR 0001)
# -------------------------------------------------------------
option(CENGINE_BUILD_ROUTING     "Build the optional routing module (cengine::routing)" ON)
option(CENGINE_BUILD_COLLISION2D "Build the optional 2D collision detection module (cengine::collision2d)" ON)
option(CENGINE_BUILD_INPUT       "Build the optional input vocabulary module (cengine::input)" ON)
option(CENGINE_BUILD_AUDIO       "Build the optional audio port module (cengine::audio)" ON)
option(CENGINE_BUILD_CAMERA2D    "Build the optional 2D camera mechanism module (cengine::camera2d)" ON)
option(CENGINE_BUILD_ANIM       "Build the optional animation clip module (cengine::anim)" ON)
option(CENGINE_BUILD_GRID2D      "Build the optional cell<->pixel grid module (cengine::grid2d)" ON)
option(CENGINE_BUILD_CAMERA3D    "Build the optional 3D camera mechanism module (cengine::camera3d)" ON)
option(CENGINE_BUILD_MATH3D      "Build the optional 3D math and transform module (cengine::math3d)" ON)
option(CENGINE_BUILD_COLLISION3D "Build the optional 3D collision module (cengine::collision3d)" ON)
option(CENGINE_BUILD_SCENE3D     "Build the optional 3D scene file module (cengine::scene3d)" ON)
option(CENGINE_BUILD_AUDIO3D     "Build the optional 3D hearing module (cengine::audio3d)" ON)
option(CENGINE_BUILD_NAVIGATION3D "Build the optional 3D navigation module (cengine::navigation3d)" ON)
option(CENGINE_BUILD_PHYSICS3D   "Build the optional 3D rigid body module (cengine::physics3d)" ON)
option(CENGINE_BUILD_TESTS       "Build the test suite" ON)
option(CENGINE_BUILD_BENCH       "Build cengine_bench, which measures instead of testing" OFF)

# -------------------------------------------------------------
# Core (sempre) + módulos opcionais
# -------------------------------------------------------------
add_subdirectory(core)

if(CENGINE_BUILD_ROUTING)
    add_subdirectory(modules/routing)
endif()

if(CENGINE_BUILD_COLLISION2D)
    add_subdirectory(modules/collision2d)
endif()

if(CENGINE_BUILD_INPUT)
    add_subdirectory(modules/input)
endif()

if(CENGINE_BUILD_AUDIO)
    add_subdirectory(modules/audio)
endif()

if(CENGINE_BUILD_CAMERA2D)
    add_subdirectory(modules/camera2d)
endif()

if(CENGINE_BUILD_ANIM)
    add_subdirectory(modules/anim)
endif()

if(CENGINE_BUILD_GRID2D)
    add_subdirectory(modules/grid2d)
endif()

# A base 3D: quem depende dela a traz junto, sem o consumidor precisar ligá-la.
if(CENGINE_BUILD_MATH3D OR CENGINE_BUILD_CAMERA3D OR CENGINE_BUILD_COLLISION3D OR CENGINE_BUILD_SCENE3D
        OR CENGINE_BUILD_AUDIO3D OR CENGINE_BUILD_NAVIGATION3D OR CENGINE_BUILD_PHYSICS3D)
    add_subdirectory(modules/math3d)
endif()

if(CENGINE_BUILD_CAMERA3D)
    add_subdirectory(modules/camera3d)
endif()

if(CENGINE_BUILD_COLLISION3D OR CENGINE_BUILD_SCENE3D OR CENGINE_BUILD_NAVIGATION3D OR CENGINE_BUILD_PHYSICS3D)
    add_subdirectory(modules/collision3d)
endif()

if(CENGINE_BUILD_SCENE3D)
    add_subdirectory(modules/scene3d)
endif()

if(CENGINE_BUILD_AUDIO3D)
    add_subdirectory(modules/audio3d)
endif()

if(CENGINE_BUILD_NAVIGATION3D)
    add_subdirectory(modules/navigation3d)
endif()

if(CENGINE_BUILD_PHYSICS3D)
    add_subdirectory(modules/physics3d)
endif()

if(CENGINE_BUILD_TESTS)
    add_subdirectory(tests)
endif()

if(CENGINE_BUILD_BENCH)
    add_subdirectory(bench)
endif()
