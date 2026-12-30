#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include <cengine/collision3d/Terrain.hpp>
#include <cengine/scene3d/Scene.hpp>

using namespace cengine::scene3d;

namespace {

/// O erro de uma linha so, que fica sendo a 2.
std::string erroDe(const std::string& linha) { return read("scene 1\n" + linha + "\n").error; }

} // namespace

// Os numeros sao da arena@42d2e5c, Fase.cpp, `cripta()`: uma coluna, um portao, onde o
// jogador nasce e a tocha.
TEST(SceneTest, LeTodosOsTiposDeLinha)
{
    const Reading r = read("scene 1\n"
                           "# a cripta\n"
                           "\n"
                           "material pedra colorMap=cripta/pedra.tex normalMap=cripta/relevo.tex tint=1,0.9,0.8\n"
                           "object coluna mesh=coluna.bin material=pedra at=-3,0,-4 rotation=0,1,0,0 scale=1,1.5,1\n"
                           "box    coluna min=-3.5,0,-4.5 max=-2.5,1.5,-3.5   # onde se bate\n"
                           "block  rampa  at=0,1,2 size=3,0.5,6 rotation=0,0.6,0,0.8\n"
                           "light  tocha  at=-3,1.85,-4 color=1,0.55,0.15 intensity=14 range=5\n"
                           "point  portao at=-6,0,-7\n"
                           "point  nasce  at=0,0,6 yaw=180\n");
    ASSERT_TRUE(r) << r.error;

    ASSERT_EQ(r.scene.materials.size(), 1u);
    EXPECT_EQ(r.scene.materials[0].name, "pedra");
    EXPECT_EQ(r.scene.materials[0].colorMap, "cripta/pedra.tex");
    EXPECT_EQ(r.scene.materials[0].normalMap, "cripta/relevo.tex");
    EXPECT_EQ(r.scene.materials[0].tint.y, 0.9f);
    EXPECT_EQ(r.scene.materials[0].opacity, 1.0f);

    ASSERT_EQ(r.scene.objects.size(), 1u);
    const Object& o = r.scene.objects[0];
    EXPECT_EQ(o.name, "coluna");
    EXPECT_EQ(o.mesh, "coluna.bin");
    EXPECT_EQ(o.material, "pedra");
    EXPECT_EQ(o.transform.position.x, -3.0f);
    EXPECT_EQ(o.transform.position.z, -4.0f);
    EXPECT_EQ(o.transform.rotation.y, 1.0f);
    EXPECT_EQ(o.transform.rotation.w, 0.0f);
    EXPECT_EQ(o.transform.scale.y, 1.5f);

    ASSERT_EQ(r.scene.boxes.size(), 1u);
    EXPECT_EQ(r.scene.boxes[0].bounds.min.x, -3.5f);
    EXPECT_EQ(r.scene.boxes[0].bounds.max.y, 1.5f);

    ASSERT_EQ(r.scene.blocks.size(), 1u);
    EXPECT_EQ(r.scene.blocks[0].name, "rampa");
    EXPECT_EQ(r.scene.blocks[0].shape.center.z, 2.0f);
    EXPECT_EQ(r.scene.blocks[0].shape.half.y, 0.25f);
    EXPECT_EQ(r.scene.blocks[0].shape.rotation.y, 0.6f);

    ASSERT_EQ(r.scene.lights.size(), 1u);
    EXPECT_EQ(r.scene.lights[0].position.y, 1.85f);
    EXPECT_EQ(r.scene.lights[0].color.y, 0.55f);
    EXPECT_EQ(r.scene.lights[0].intensity, 14.0f);
    EXPECT_EQ(r.scene.lights[0].range, 5.0f);

    ASSERT_EQ(r.scene.points.size(), 2u);
    EXPECT_EQ(r.scene.points[0].yaw, 0.0f);
    EXPECT_EQ(r.scene.points[1].yaw, std::acos(-1.0f)); // o mesmo float que o jogo escreve
}

TEST(SceneTest, OQueNaoEObrigatorioTemPadrao)
{
    const Reading r = read("scene 1\nobject chao mesh=chao.bin");
    ASSERT_TRUE(r) << r.error;
    const Object& o = r.scene.objects.at(0);
    EXPECT_TRUE(o.material.empty());
    EXPECT_EQ(o.transform.position.x, 0.0f);
    EXPECT_EQ(o.transform.rotation.w, 1.0f);
    EXPECT_EQ(o.transform.scale.x, 1.0f);
}

TEST(SceneTest, ONomePodeSeRepetirEAOrdemEADoArquivo)
{
    const Reading r = read("scene 1\npoint portao at=1,0,0\npoint saida at=2,0,0\npoint portao at=3,0,0\n");
    ASSERT_TRUE(r) << r.error;
    ASSERT_EQ(r.scene.points.size(), 3u);
    EXPECT_EQ(r.scene.points[0].name, "portao");
    EXPECT_EQ(r.scene.points[1].name, "saida");
    EXPECT_EQ(r.scene.points[2].position.x, 3.0f);
}

TEST(SceneTest, OMaterialDoObjetoTemDeEstarNoArquivoAntesOuDepois)
{
    EXPECT_TRUE(read("scene 1\nobject a mesh=a.bin material=b\nmaterial b tint=1,0,0"));
    EXPECT_EQ(read("scene 1\nobject z mesh=z.bin\n\nobject a mesh=a.bin material=b\nmaterial c").error,
              "line 4: unknown material 'b'");
    EXPECT_EQ(read("scene 1\nmaterial b\nmaterial c\nmaterial b").error, "line 4: repeated material 'b'");
}

TEST(SceneTest, AceitaOQueOsEditoresFazem)
{
    const std::string unix = "scene 1\nbox a min=0,0,0 max=1,1,1\n";
    std::string       windows = "\xEF\xBB\xBF";
    for (const char c: unix)
    {
        windows += c == '\n' ? "\r\n" : std::string(1, c);
    }
    EXPECT_EQ(read(windows).scene.boxes.size(), 1u) << read(windows).error;
    EXPECT_EQ(read("scene 1\n\tbox\ta   min=0,0,0\tmax=1,1,1").scene.boxes.size(), 1u); // sem fim de linha
    EXPECT_TRUE(read("# so depois do comentario\n\nscene 1")); // um lugar vazio nao e erro
}

TEST(SceneTest, ErroDizALinhaEOQueHaNela)
{
    const std::vector<std::pair<std::string, std::string>> casos = {
        { "porta a at=0,0,0", "unknown kind 'porta'" },
        { "scene 1", "unknown kind 'scene'" },
        { "box", "expected a name first" },
        { "box min=0,0,0 max=1,1,1", "expected a name first" },
        { "box a min=0,0,0", "missing field 'max'" },
        { "box a min=0,0,0 max=1,1,1 cor=2", "unknown field 'cor'" },
        { "box a min=0,0,0 min=0,0,0 max=1,1,1", "repeated field 'min'" },
        { "box a min=0,0,0 max", "expected field=value, got 'max'" },
        { "box a min= max=1,1,1", "expected field=value, got 'min='" },
        { "box a min=0,0,0 max=1, 1,1", "expected field=value, got '1,1'" },
        { "box a min=0,0,0 max=1,1", "'max' needs 3 numbers, got '1,1'" },
        { "box a min=0,0,0 max=1,1,1,1", "'max' needs 3 numbers, got '1,1,1,1'" },
        { "box a min=0,0,0 max=1,1,1m", "'max' needs 3 numbers, got '1,1,1m'" },
        { "box a min=0,0,0 max=1,1,inf", "'max' needs 3 numbers, got '1,1,inf'" },
        { "box a min=0,0,nan max=1,1,1", "'min' needs 3 numbers, got '0,0,nan'" },
        { "box a min=0,0,0 max=1,1,1e99", "'max' needs 3 numbers, got '1,1,1e99'" },
        { "box a min=0,0,0 max=1,0,1", "'min' must be below 'max' on every axis" },
        { "block a at=0,0,0", "missing field 'size'" },
        { "block a at=0,0,0 size=1,0,1", "'size' must be above zero on every axis" },
        { "block a at=0,0,0 size=1,1,1 rotation=0,0,0,2", "'rotation' is not a unit quaternion" },
        { "object a at=0,0,0", "missing field 'mesh'" },
        { "object a mesh=a.bin rotation=0,0,0,2", "'rotation' is not a unit quaternion" },
        { "object a mesh=a.bin scale=1,0,1", "'scale' has a zero" },
        { "light a at=0,0,0 color=1,1,1 intensity=1", "missing field 'range'" },
        { "light a at=0,0,0 color=1,1,1 intensity=1 range=0", "'range' must be above zero" },
        { "light a at=0,0,0 color=1,-1,1 intensity=1 range=1", "'color' is negative" },
        { "light a at=0,0,0 color=1,1,1 intensity=x range=1", "'intensity' needs 1 number, got 'x'" },
        { "material a opacity=0", "'opacity' must be above 0, up to 1" },
        { "material a tint=-1,0,0", "'tint' is negative" },
        { "material a color=1,1,1", "unknown field 'color'" },
        { "point a", "missing field 'at'" },
    };
    for (const auto& [linha, esperado]: casos)
    {
        EXPECT_EQ(erroDe(linha), "line 2: " + esperado) << linha;
    }
    EXPECT_EQ(read("scene 1\n# um\n\nbox a min=0,0,0 max=1,1,1\nponto b").error, "line 5: unknown kind 'ponto'");
}

TEST(SceneTest, SemOCabecalhoNaoEUmaCena)
{
    EXPECT_EQ(read("").error, "empty: expected 'scene 1' first");
    EXPECT_EQ(read("# nada\n").error, "empty: expected 'scene 1' first");
    EXPECT_EQ(read("box a min=0,0,0 max=1,1,1").error, "line 1: expected 'scene 1' first");
    EXPECT_EQ(read("scene 2").error, "line 1: expected 'scene 1' first");
    EXPECT_EQ(read("scene 1 2").error, "line 1: expected 'scene 1' first");
}

TEST(SceneTest, ComErroNaoSobraMetadeDeUmLugar)
{
    const Reading r = read("scene 1\nbox a min=0,0,0 max=1,1,1\nbox b\n");
    EXPECT_FALSE(r);
    EXPECT_TRUE(r.scene.boxes.empty());
}

TEST(SceneTest, LeDeUmArquivoEOErroDizQual)
{
    const auto pasta = std::filesystem::temp_directory_path();
    const auto bom = pasta / "cengine_scene3d_bom.scene";
    const auto ruim = pasta / "cengine_scene3d_ruim.scene";
    std::ofstream(bom) << "scene 1\npoint a at=1,2,3\n";
    std::ofstream(ruim) << "scene 1\npoint a\n";

    const Reading lido = readFile(bom);
    ASSERT_TRUE(lido) << lido.error;
    EXPECT_EQ(lido.scene.points.at(0).position.y, 2.0f);
    EXPECT_EQ(readFile(ruim).error, ruim.string() + ": line 2: missing field 'at'");
    std::filesystem::remove(bom);
    std::filesystem::remove(ruim);
    EXPECT_EQ(readFile(bom).error, bom.string() + ": could not open");
}

// Um arquivo estragado pode dar erro, mas nunca derruba nem trava.
TEST(SceneTest, TextoEstragadoNuncaDerruba)
{
    const std::string bom = "scene 1\nmaterial m tint=1,1,1\nobject a mesh=a.bin material=m at=1,2,3 rotation=0,0,0,1\nbox b min=0,0,0 max=1,1,1\n"
                            "light c at=0,0,0 color=1,1,1 intensity=1 range=2\npoint d at=0,0,0 yaw=90\n";
    const std::string letras{ "=,.-# \n\r\t0e\"\0\xff", 14 };
    std::mt19937      sorteio(41);
    int               erros = 0;
    for (int i = 0; i < 20000; ++i)
    {
        std::string texto = bom;
        for (int n = 0; n < 3 && !texto.empty(); ++n)
        {
            const std::size_t onde = sorteio() % texto.size();
            switch (sorteio() % 3)
            {
            case 0:
                texto[onde] = letras[sorteio() % letras.size()];
                break;
            case 1:
                texto.erase(onde, 1 + sorteio() % 5);
                break;
            default:
                texto.resize(onde + 1);
                break;
            }
        }
        erros += !read(texto);
    }
    EXPECT_GT(erros, 5000);
}

TEST(SceneTest, LeUmTerreno)
{
    const Reading r = read("scene 1\n"
                           "terrain morro at=-1,0.5,-2 cell=0.5\n"
                           "# de -Z para +Z\n"
                           "row 0,1,-2.5\n"
                           "\n"
                           "row 3,4,5\n"
                           "point nasce at=0,0,0\n");
    ASSERT_TRUE(r) << r.error;
    const Terrain& t = r.scene.terrain;
    EXPECT_EQ(t.name, "morro");
    EXPECT_EQ(t.heights, (std::vector<float>{ 0.0f, 1.0f, -2.5f, 3.0f, 4.0f, 5.0f }));
    EXPECT_EQ(t.columns, 3);
    EXPECT_EQ(t.rows, 2);
    EXPECT_EQ(r.scene.points.size(), 1u);
    // Na colisao, cada altura no lugar dela.
    EXPECT_FLOAT_EQ(*cengine::collision3d::heightAt(t.shape(), -1.0f, -1.5f), 3.5f);
    EXPECT_FLOAT_EQ(*cengine::collision3d::heightAt(t.shape(), 0.0f, -2.0f), -2.0f);

    EXPECT_TRUE(read("scene 1\n").scene.terrain.empty());
}

TEST(SceneTest, OTerrenoErradoERecusado)
{
    const std::string t = "terrain m cell=1\n";
    EXPECT_EQ(erroDe("terrain m\nrow 0,0\nrow 0,0"), "line 2: missing field 'cell'");
    EXPECT_EQ(erroDe("terrain m cell=0\nrow 0,0\nrow 0,0"), "line 2: 'cell' must be above zero");
    EXPECT_EQ(erroDe(t), "line 2: a terrain needs 2 or more rows below it");
    EXPECT_EQ(erroDe(t + "row 0,0\npoint p at=0,0,0"), "line 2: a terrain needs 2 or more rows below it");
    EXPECT_EQ(erroDe("row 0,0"), "line 2: 'row' must come right below its terrain");
    EXPECT_EQ(erroDe(t + "row 0,0\nrow 0,0\npoint p at=0,0,0\nrow 0,0"), "line 6: 'row' must come right below its terrain");
    EXPECT_EQ(erroDe(t + "row 0,0\nrow 0,0,0"), "line 4: 'row' has 3 heights, and the first one has 2");
    EXPECT_EQ(erroDe(t + "row 0"), "line 3: 'row' needs 2 or more heights");
    EXPECT_EQ(erroDe(t + "row"), "line 3: 'row' needs 2 or more heights");
    for (const char* ruim: { "0,,0", "0,0,", ",0,0", "0,a", "0,nan", "0,1e99" })
    {
        EXPECT_EQ(erroDe(t + "row " + ruim), "line 3: 'row' needs numbers separated by commas") << ruim;
    }
    EXPECT_EQ(erroDe(t + "row 0, 0"), "line 3: 'row' needs numbers separated by commas");
    EXPECT_EQ(erroDe(t + "row 0,0 1"), "line 3: 'row' needs numbers separated by commas, without spaces");
    EXPECT_EQ(erroDe(t + "row 0,0\nrow 0,0\n" + t + "row 0,0\nrow 0,0"), "line 5: only one terrain per file");
}
