#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

// O `cengine.props` cita cada módulo pelo nome. Um módulo novo que ninguém pusesse lá
// passaria nesta suíte e faltaria só para quem compila com o MSBuild.
TEST(PropsTest, TodoModuloEstaNoCenginePropsEcomOsCpps)
{
    namespace fs = std::filesystem;
    const fs::path raiz{ CENGINE_RAIZ };

    std::ifstream arquivo(raiz / "cengine.props");
    ASSERT_TRUE(arquivo) << "cengine.props nao abriu";
    std::stringstream lido;
    lido << arquivo.rdbuf();
    const std::string props = lido.str();

    int modulos = 0;
    for (const auto& pasta : fs::directory_iterator(raiz / "modules"))
    {
        if (!fs::exists(pasta.path() / "CMakeLists.txt"))
        {
            continue;
        }
        ++modulos;
        const std::string caminho = "modules\\" + pasta.path().filename().string();
        EXPECT_NE(props.find(caminho + "\\include<"), std::string::npos)
            << caminho << " nao tem a pasta de inclusao no cengine.props";

        const fs::path fontes = pasta.path() / "src";
        const bool temCpp = fs::exists(fontes)
            && std::any_of(fs::directory_iterator(fontes), fs::directory_iterator{},
                           [](const auto& f) { return f.path().extension() == ".cpp"; });
        if (temCpp)
        {
            EXPECT_NE(props.find(caminho + "\\src\\*.cpp\""), std::string::npos)
                << caminho << " tem .cpp e nao entra no ClCompile do cengine.props";
        }
    }
    EXPECT_GT(modulos, 0);
}
