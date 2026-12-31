# -------------------------------------------------------------
# cengine::math3d — vetor, rotação, matriz e a pose de um objeto no mundo
#
# É a base que `camera3d` e `collision3d` compartilham: sem ela, cada módulo 3D
# declararia o próprio `Vec3` e o jogo passaria a vida convertendo entre eles.
# Quem liga um dos dois ganha este junto (ver o CMakeLists da raiz).
# -------------------------------------------------------------
add_library(cengine_math3d STATIC
    src/Bounds.cpp
    src/Limb.cpp
    src/Math.cpp
    src/Transform.cpp
)
add_library(cengine::math3d ALIAS cengine_math3d)

target_include_directories(cengine_math3d PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(cengine_math3d PUBLIC cxx_std_23)

set_target_properties(cengine_math3d PROPERTIES OUTPUT_NAME "cengine_math3d")
