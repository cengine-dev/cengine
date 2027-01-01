# Quanto custa cada pergunta, conforme o lugar cresce. Nao e teste: nao reprova nada, e so roda quando se pede.
add_executable(cengine_bench bench.cpp)
target_link_libraries(cengine_bench PRIVATE cengine::collision3d)
