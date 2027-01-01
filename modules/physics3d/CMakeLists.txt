# -------------------------------------------------------------
# cengine::physics3d — corpos soltos: caem, tombam, rolam e empilham
#
# Usa as formas e os contatos da collision3d. Quem anda continua no `walk`.
# -------------------------------------------------------------
add_library(cengine_physics3d STATIC
    src/Solver.cpp
    src/World.cpp
)
add_library(cengine::physics3d ALIAS cengine_physics3d)

target_include_directories(cengine_physics3d PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(cengine_physics3d PUBLIC cengine::math3d cengine::collision3d)

target_compile_features(cengine_physics3d PUBLIC cxx_std_23)

set_target_properties(cengine_physics3d PROPERTIES OUTPUT_NAME "cengine_physics3d")
