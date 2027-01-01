# Configuração dos testes

# -------------------------------------------------------------
# 1. Configurar o download e build do GoogleTest (GTest)
# -------------------------------------------------------------
include(FetchContent)

FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.17.0
)

FetchContent_MakeAvailable(googletest)

# -------------------------------------------------------------
# 2. Executável de testes — sempre inclui a camada core
# -------------------------------------------------------------
add_executable(cengine_tests
    "${CMAKE_CURRENT_SOURCE_DIR}/main.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/EngineManagerTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/integration/EngineManagerIntegrationTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/VersionTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/ProfilerTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/PropsTest.cpp"
)

# A versao anunciada e a raiz do repo, para o VersionTest conferir o CHANGELOG
# contra o que o build carrega. Vem do CMake porque o teste NAO deve adivinhar
# onde o repositorio esta — caminho adivinhado que nao resolve viraria "o teste
# pulou", que e o oposto do que ele existe para fazer (mesma disciplina do
# DIORAMA_RAIZ no lab).
target_compile_definitions(cengine_tests PRIVATE
    CENGINE_VERSION="${cengine_VERSION}"
    CENGINE_RAIZ="${CMAKE_CURRENT_SOURCE_DIR}/.."
)

target_link_libraries(cengine_tests
  PRIVATE
  cengine::core
  gtest_main
  gmock_main
)

# -------------------------------------------------------------
# 3. Testes do módulo routing — só quando o módulo está habilitado
#    (evita linkar cengine::routing quando -DCENGINE_BUILD_ROUTING=OFF)
# -------------------------------------------------------------
if(CENGINE_BUILD_ROUTING)
  target_sources(cengine_tests
    PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/routing/FlowRouterTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/routing/GameManagerTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/routing/RouterInMemoryTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/routing/SceneRepositoryTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/routing/SceneStackTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/routing/integration/SceneLifetimeTest.cpp"
  )
  target_link_libraries(cengine_tests PRIVATE cengine::routing)
endif()

# -------------------------------------------------------------
# 3b. Testes do módulo collision2d — só quando o módulo está habilitado
# -------------------------------------------------------------
if(CENGINE_BUILD_COLLISION2D)
  target_sources(cengine_tests
    PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/collision2d/IntersectsTest.cpp"
  )
  target_link_libraries(cengine_tests PRIVATE cengine::collision2d)
endif()

# -------------------------------------------------------------
# 3c. Testes do módulo input — só quando o módulo está habilitado
# -------------------------------------------------------------
if(CENGINE_BUILD_INPUT)
  target_sources(cengine_tests
    PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/input/KeyboardTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/input/MouseTest.cpp"
  )
  target_link_libraries(cengine_tests PRIVATE cengine::input)
endif()

# -------------------------------------------------------------
# 3d. Testes do módulo audio — só quando o módulo está habilitado
# -------------------------------------------------------------
if(CENGINE_BUILD_AUDIO)
  target_sources(cengine_tests
    PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/audio/PlayerTest.cpp"
  )
  target_link_libraries(cengine_tests PRIVATE cengine::audio)
endif()

# -------------------------------------------------------------
# 3e. Testes do módulo camera2d — só quando o módulo está habilitado
# -------------------------------------------------------------
if(CENGINE_BUILD_CAMERA2D)
  target_sources(cengine_tests
    PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/camera2d/ViewportTest.cpp"
  )
  target_link_libraries(cengine_tests PRIVATE cengine::camera2d)
endif()

# -------------------------------------------------------------
# 3e-bis. Testes do módulo camera3d — só quando o módulo está habilitado
# -------------------------------------------------------------
if(CENGINE_BUILD_CAMERA3D)
  target_sources(cengine_tests
    PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/camera3d/CameraTest.cpp"
  )
  target_link_libraries(cengine_tests PRIVATE cengine::camera3d)
endif()

# -------------------------------------------------------------
# 3e-ter. Testes do módulo math3d — com a câmera, porque um deles prova que os
#         dois falam os mesmos tipos
# -------------------------------------------------------------
if(CENGINE_BUILD_MATH3D AND CENGINE_BUILD_CAMERA3D)
  target_sources(cengine_tests
    PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/math3d/BoundsTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/math3d/LimbTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/math3d/TurnTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/math3d/TransformTest.cpp"
  )
  target_link_libraries(cengine_tests PRIVATE cengine::math3d cengine::camera3d)
endif()

# -------------------------------------------------------------
# 3e-quater. Testes do módulo collision3d — só quando o módulo está habilitado
# -------------------------------------------------------------
if(CENGINE_BUILD_COLLISION3D)
  target_sources(cengine_tests
    PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/collision3d/Collision3dTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/collision3d/CarryTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/collision3d/CrowdTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/collision3d/FeetTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/collision3d/IndexTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/collision3d/ManifoldTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/collision3d/ObbTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/collision3d/RampTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/collision3d/TerrainTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/collision3d/TerrainWalkTest.cpp"
  )
  target_link_libraries(cengine_tests PRIVATE cengine::collision3d)
endif()

# -------------------------------------------------------------
# 3e-quinquies. Testes do módulo scene3d — só quando o módulo está habilitado
# -------------------------------------------------------------
if(CENGINE_BUILD_SCENE3D)
  target_sources(cengine_tests
    PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/scene3d/SceneTest.cpp"
  )
  target_link_libraries(cengine_tests PRIVATE cengine::scene3d)
endif()

# -------------------------------------------------------------
# 3e-sexies. Testes do módulo audio3d — só quando o módulo está habilitado
# -------------------------------------------------------------
if(CENGINE_BUILD_AUDIO3D)
  target_sources(cengine_tests
    PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/audio3d/HearingTest.cpp"
  )
  target_link_libraries(cengine_tests PRIVATE cengine::audio3d)
endif()

# -------------------------------------------------------------
# 3e-septies. Testes do módulo navigation3d — só quando o módulo está habilitado
# -------------------------------------------------------------
if(CENGINE_BUILD_NAVIGATION3D)
  target_sources(cengine_tests
    PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/navigation3d/FollowerTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/navigation3d/NavMapTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/navigation3d/PathTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/navigation3d/RampNavTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/navigation3d/RefreshTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/navigation3d/SurroundTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/navigation3d/TerrainNavTest.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/navigation3d/TurnsTest.cpp"
  )
  target_link_libraries(cengine_tests PRIVATE cengine::navigation3d)
endif()

# -------------------------------------------------------------
# 3e-octies. Testes do módulo physics3d — só quando o módulo está habilitado
# -------------------------------------------------------------
if(CENGINE_BUILD_PHYSICS3D)
  target_sources(cengine_tests
    PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/physics3d/WorldTest.cpp"
  )
  target_link_libraries(cengine_tests PRIVATE cengine::physics3d)
endif()

# -------------------------------------------------------------
# 3f. Testes do módulo anim — só quando o módulo está habilitado
# -------------------------------------------------------------
if(CENGINE_BUILD_ANIM)
  target_sources(cengine_tests
    PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/anim/AnimatorTest.cpp"
  )
  target_link_libraries(cengine_tests PRIVATE cengine::anim)
endif()

# -------------------------------------------------------------
# 3g. Testes do módulo grid2d — só quando o módulo está habilitado
# -------------------------------------------------------------
if(CENGINE_BUILD_GRID2D)
  target_sources(cengine_tests
    PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/grid2d/GridTest.cpp"
  )
  target_link_libraries(cengine_tests PRIVATE cengine::grid2d)
endif()

# -------------------------------------------------------------
# 3h. Todo cabeçalho público compila depois do windows.h, que tem macros chamadas
#     `near`, `far` e `small`. Em qualquer sistema, e com os cabeçalhos novos sozinhos.
# -------------------------------------------------------------
if(CENGINE_BUILD_ROUTING AND CENGINE_BUILD_COLLISION2D AND CENGINE_BUILD_INPUT AND CENGINE_BUILD_AUDIO AND CENGINE_BUILD_CAMERA2D
        AND CENGINE_BUILD_ANIM AND CENGINE_BUILD_GRID2D AND CENGINE_BUILD_CAMERA3D AND CENGINE_BUILD_SCENE3D AND CENGINE_BUILD_AUDIO3D
        AND CENGINE_BUILD_NAVIGATION3D AND CENGINE_BUILD_PHYSICS3D)
  file(GLOB PUBLIC_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/../core/include/cengine/core/*.hpp"
                                             "${CMAKE_CURRENT_SOURCE_DIR}/../modules/*/include/cengine/*/*.hpp")
  # As da biblioteca padrao vem antes: sao elas que nao aguentam as macros.
  set(WINDOWS_MACROS "#include <algorithm>\n#include <chrono>\n#include <cmath>\n#include <functional>\n#include <memory>\n#include <optional>\n#include <span>\n#include <string>\n#include <thread>\n#include <vector>\n#define near\n#define far\n#define small char\n")
  foreach(HEADER IN LISTS PUBLIC_HEADERS)
    string(APPEND WINDOWS_MACROS "#include \"${HEADER}\"\n")
  endforeach()
  file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/WindowsMacros.cpp" CONTENT "${WINDOWS_MACROS}" @ONLY)
  target_sources(cengine_tests PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/WindowsMacros.cpp")
endif()

# -------------------------------------------------------------
# 4. Includes e propriedades
# -------------------------------------------------------------
# Permite incluir os mocks como <mock/MockXxx.hpp>
target_include_directories(cengine_tests
  PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
)

set_target_properties(cengine_tests PROPERTIES
  CXX_STANDARD 23
  CXX_STANDARD_REQUIRED ON
)

# -------------------------------------------------------------
# 5. Registrar no CTest
# -------------------------------------------------------------
include(GoogleTest)

gtest_discover_tests(cengine_tests)
