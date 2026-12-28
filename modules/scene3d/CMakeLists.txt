# -------------------------------------------------------------
# cengine::scene3d — o que há num lugar, lido de um arquivo de texto
#
# Objetos para desenhar, caixas, luzes e pontos, cada um com um nome. O que cada
# nome quer dizer é do jogo. Não carrega malha nem desenha.
# -------------------------------------------------------------
add_library(cengine_scene3d STATIC
    src/SceneFile.cpp
)
add_library(cengine::scene3d ALIAS cengine_scene3d)

target_include_directories(cengine_scene3d PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(cengine_scene3d PUBLIC cengine::math3d cengine::collision3d)

target_compile_features(cengine_scene3d PUBLIC cxx_std_23)

set_target_properties(cengine_scene3d PROPERTIES OUTPUT_NAME "cengine_scene3d")
