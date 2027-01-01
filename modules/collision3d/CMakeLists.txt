# -------------------------------------------------------------
# cengine::collision3d — esfera, caixa, cápsula e raio
#
# Diz se duas formas se tocam, por onde separá-las, e leva uma cápsula pelo
# mundo sem atravessar caixas. As caixas podem estar giradas. Não tem massa nem impulso.
# -------------------------------------------------------------
add_library(cengine_collision3d STATIC
    src/Carry.cpp
    src/Footing.cpp
    src/Contact.cpp
    src/Crowd.cpp
    src/Feet.cpp
    src/Index.cpp
    src/Raycast.cpp
    src/Manifold.cpp
    src/Slide.cpp
    src/Sweep.cpp
    src/Terrain.cpp
    src/Walk.cpp
)
add_library(cengine::collision3d ALIAS cengine_collision3d)

target_include_directories(cengine_collision3d PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(cengine_collision3d PUBLIC cengine::math3d)

target_compile_features(cengine_collision3d PUBLIC cxx_std_23)

set_target_properties(cengine_collision3d PROPERTIES OUTPUT_NAME "cengine_collision3d")
