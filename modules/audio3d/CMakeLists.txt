# -------------------------------------------------------------
# cengine::audio3d — com que volume e de que lado chega um som
#
# Só a conta. Quem toca é a plataforma, e que som é, o jogo.
# -------------------------------------------------------------
add_library(cengine_audio3d STATIC
    src/Hearing.cpp
)
add_library(cengine::audio3d ALIAS cengine_audio3d)

target_include_directories(cengine_audio3d PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(cengine_audio3d PUBLIC cengine::math3d)

target_compile_features(cengine_audio3d PUBLIC cxx_std_23)

set_target_properties(cengine_audio3d PROPERTIES OUTPUT_NAME "cengine_audio3d")
