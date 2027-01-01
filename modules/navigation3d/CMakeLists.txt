# -------------------------------------------------------------
# cengine::navigation3d — por onde um corpo pode andar
#
# Monta o mapa só com as caixas da colisão: escada, beirada e passagem estreita
# aparecem sozinhas. Quem persegue quem é do jogo.
# -------------------------------------------------------------
add_library(cengine_navigation3d STATIC
    src/Follower.cpp
    src/NavMap.cpp
    src/Path.cpp
    src/Surround.cpp
)
add_library(cengine::navigation3d ALIAS cengine_navigation3d)

target_include_directories(cengine_navigation3d PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# O mapa se monta em varias linhas de execucao.
set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)
target_link_libraries(cengine_navigation3d PUBLIC cengine::math3d cengine::collision3d PRIVATE Threads::Threads)

target_compile_features(cengine_navigation3d PUBLIC cxx_std_23)

set_target_properties(cengine_navigation3d PROPERTIES OUTPUT_NAME "cengine_navigation3d")
