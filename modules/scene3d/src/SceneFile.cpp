#include <cengine/scene3d/Scene.hpp>

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iterator>
#include <numbers>
#include <optional>
#include <span>
#include <system_error>
#include <utility>

namespace cengine::scene3d {
namespace {

constexpr std::string_view kBlank = " \t\r";

/// Tira a primeira palavra de `rest`. Vazia quando acabou.
std::string_view nextWord(std::string_view& rest)
{
    const std::size_t start = rest.find_first_not_of(kBlank);
    if (start == std::string_view::npos)
    {
        rest = {};
        return {};
    }
    rest.remove_prefix(start);
    const std::string_view word = rest.substr(0, rest.find_first_of(kBlank));
    rest.remove_prefix(word.size());
    return word;
}

std::string inQuotes(const std::string_view text) { return "'" + std::string(text) + "'"; }

/// Exatamente `N` numeros separados por virgula, e mais nada.
template<std::size_t N>
std::optional<std::array<float, N>> parseNumbers(std::string_view text)
{
    std::array<float, N> numbers = {};
    for (std::size_t i = 0; i < N; ++i)
    {
        const char* const end = text.data() + text.size();
        const auto [stop, problem] = std::from_chars(text.data(), end, numbers[i]);
        if (problem != std::errc{} || !std::isfinite(numbers[i])) // ele aceita "inf" e "nan"
        {
            return std::nullopt;
        }
        text.remove_prefix(static_cast<std::size_t>(stop - text.data()));
        if (i + 1 < N)
        {
            if (!text.starts_with(','))
            {
                return std::nullopt;
            }
            text.remove_prefix(1);
        }
    }
    return text.empty() ? std::optional(numbers) : std::nullopt;
}

/// Os `campo=valor` de uma linha. Cada leitura gasta o campo; o que sobra no fim e
/// desconhecido. Guarda o primeiro erro, e dali em diante nao faz mais nada.
class Fields
{
public:
    explicit Fields(std::string_view rest)
    {
        for (std::string_view word = nextWord(rest); !word.empty(); word = nextWord(rest))
        {
            const std::size_t equals = word.find('=');
            if (equals == std::string_view::npos || equals == 0 || equals + 1 == word.size())
            {
                fail("expected field=value, got " + inQuotes(word));
                return;
            }
            const std::string_view key = word.substr(0, equals);
            for (const Field& f: m_fields)
            {
                if (f.key == key)
                {
                    fail("repeated field " + inQuotes(key));
                    return;
                }
            }
            m_fields.push_back({ key, word.substr(equals + 1) });
        }
    }

    void text(const std::string_view key, std::string& into, const bool required)
    {
        if (const auto value = take(key, required))
        {
            into = *value;
        }
    }

    void vector(const std::string_view key, Vec3& into, const bool required)
    {
        if (const auto n = numbers<3>(key, required))
        {
            into = { (*n)[0], (*n)[1], (*n)[2] };
        }
    }

    void number(const std::string_view key, float& into, const bool required)
    {
        if (const auto n = numbers<1>(key, required))
        {
            into = (*n)[0];
        }
    }

    void rotation(const std::string_view key, math3d::Quat& into)
    {
        if (const auto n = numbers<4>(key, false))
        {
            into = { (*n)[0], (*n)[1], (*n)[2], (*n)[3] };
            const float size = std::sqrt(into.x * into.x + into.y * into.y + into.z * into.z + into.w * into.w);
            require(std::fabs(size - 1.0f) < 1e-3f, "'rotation' is not a unit quaternion");
        }
    }

    void require(const bool condition, const char* const what)
    {
        if (!condition)
        {
            fail(what);
        }
    }

    /// O erro da linha, depois de lidos todos os campos que ela pode ter.
    [[nodiscard]] std::string finish()
    {
        for (const Field& f: m_fields)
        {
            if (!f.used)
            {
                fail("unknown field " + inQuotes(f.key));
            }
        }
        return std::move(m_error);
    }

private:
    struct Field
    {
        std::string_view key;
        std::string_view value;
        bool             used = false;
    };

    void fail(std::string what)
    {
        if (m_error.empty())
        {
            m_error = std::move(what);
        }
    }

    std::optional<std::string_view> take(const std::string_view key, const bool required)
    {
        for (Field& f: m_fields)
        {
            if (f.key == key)
            {
                f.used = true;
                return f.value;
            }
        }
        if (required)
        {
            fail("missing field " + inQuotes(key));
        }
        return std::nullopt;
    }

    template<std::size_t N>
    std::optional<std::array<float, N>> numbers(const std::string_view key, const bool required)
    {
        const auto value = take(key, required);
        if (!value)
        {
            return std::nullopt;
        }
        const auto parsed = parseNumbers<N>(*value);
        if (!parsed)
        {
            fail(inQuotes(key) + " needs " + std::to_string(N) + (N == 1 ? " number" : " numbers") + ", got " +
                 inQuotes(*value));
        }
        return parsed;
    }

    std::vector<Field> m_fields;
    std::string        m_error;
};

void readMaterial(Fields& fields, Material& material)
{
    fields.text("colorMap", material.colorMap, false);
    fields.text("normalMap", material.normalMap, false);
    fields.vector("tint", material.tint, false);
    fields.number("opacity", material.opacity, false);
    fields.require(material.tint.x >= 0.0f && material.tint.y >= 0.0f && material.tint.z >= 0.0f, "'tint' is negative");
    fields.require(material.opacity > 0.0f && material.opacity <= 1.0f, "'opacity' must be above 0, up to 1");
}

void readObject(Fields& fields, Object& object)
{
    fields.text("mesh", object.mesh, true);
    fields.text("material", object.material, false);
    fields.vector("at", object.transform.position, false);
    fields.rotation("rotation", object.transform.rotation);
    fields.vector("scale", object.transform.scale, false);

    const Vec3& s = object.transform.scale;
    fields.require(s.x != 0.0f && s.y != 0.0f && s.z != 0.0f, "'scale' has a zero");
}

void readBlock(Fields& fields, Block& block)
{
    Vec3 size = {};
    fields.vector("at", block.shape.center, true);
    fields.vector("size", size, true);
    fields.rotation("rotation", block.shape.rotation);
    fields.require(size.x > 0.0f && size.y > 0.0f && size.z > 0.0f, "'size' must be above zero on every axis");
    block.shape.half = size * 0.5f;
}

void readBox(Fields& fields, Box& box)
{
    const Vec3& min = box.bounds.min;
    const Vec3& max = box.bounds.max;
    fields.vector("min", box.bounds.min, true);
    fields.vector("max", box.bounds.max, true);
    fields.require(min.x < max.x && min.y < max.y && min.z < max.z, "'min' must be below 'max' on every axis");
}

void readLight(Fields& fields, Light& light)
{
    fields.vector("at", light.position, true);
    fields.vector("color", light.color, true);
    fields.number("intensity", light.intensity, true);
    fields.number("range", light.range, true);
    fields.require(light.color.x >= 0.0f && light.color.y >= 0.0f && light.color.z >= 0.0f, "'color' is negative");
    fields.require(light.intensity >= 0.0f, "'intensity' is negative");
    fields.require(light.range > 0.0f, "'range' must be above zero");
}

void readPoint(Fields& fields, Point& point)
{
    float degrees = 0.0f;
    fields.vector("at", point.position, true);
    fields.number("yaw", degrees, false);
    point.yaw = static_cast<float>(degrees * std::numbers::pi / 180.0);
}

void readTerrain(Fields& fields, Terrain& terrain)
{
    fields.vector("at", terrain.origin, false);
    fields.number("cell", terrain.cell, true);
    fields.require(terrain.cell > 0.0f, "'cell' must be above zero");
}

/// As alturas de uma fileira, separadas por virgula.
std::string readRow(std::string_view rest, Terrain& terrain)
{
    std::string_view  numbers = nextWord(rest);
    const std::size_t before = terrain.heights.size();
    while (!numbers.empty())
    {
        const std::size_t comma = numbers.find(',');
        const auto        height = parseNumbers<1>(numbers.substr(0, comma));
        if (!height || comma + 1 == numbers.size())
        {
            return "'row' needs numbers separated by commas";
        }
        terrain.heights.push_back((*height)[0]);
        numbers.remove_prefix(comma == std::string_view::npos ? numbers.size() : comma + 1);
    }
    if (!nextWord(rest).empty())
    {
        return "'row' needs numbers separated by commas, without spaces";
    }
    const auto columns = static_cast<int>(terrain.heights.size() - before);
    if (columns < 2)
    {
        return "'row' needs 2 or more heights";
    }
    if (terrain.rows > 0 && columns != terrain.columns)
    {
        return "'row' has " + std::to_string(columns) + " heights, and the first one has " + std::to_string(terrain.columns);
    }
    terrain.columns = columns;
    ++terrain.rows;
    return {};
}

template<typename Item>
std::string readItem(std::string_view rest, std::vector<Item>& into, void (*const readFields)(Fields&, Item&))
{
    Item item = {};
    item.name = nextWord(rest);
    if (item.name.empty() || item.name.find('=') != std::string::npos)
    {
        return "expected a name first";
    }
    Fields fields{ rest };
    readFields(fields, item);
    std::string error = fields.finish();
    if (error.empty())
    {
        into.push_back(std::move(item));
    }
    return error;
}

bool hasMaterial(const std::span<const Material> materials, const std::string_view name)
{
    return std::any_of(materials.begin(), materials.end(), [&](const Material& m) { return m.name == name; });
}

std::string readLine(const std::string_view kind, const std::string_view rest, Scene& scene)
{
    if (kind == "material")
    {
        std::string error = readItem(rest, scene.materials, readMaterial);
        if (error.empty() && hasMaterial(std::span(scene.materials).first(scene.materials.size() - 1),
                                         scene.materials.back().name))
        {
            error = "repeated material " + inQuotes(scene.materials.back().name);
        }
        return error;
    }
    if (kind == "object")
    {
        return readItem(rest, scene.objects, readObject);
    }
    if (kind == "box")
    {
        return readItem(rest, scene.boxes, readBox);
    }
    if (kind == "block")
    {
        return readItem(rest, scene.blocks, readBlock);
    }
    if (kind == "light")
    {
        return readItem(rest, scene.lights, readLight);
    }
    if (kind == "point")
    {
        return readItem(rest, scene.points, readPoint);
    }
    if (kind == "terrain")
    {
        std::vector<Terrain> read;
        std::string          error = !scene.terrain.name.empty() ? "only one terrain per file" : readItem(rest, read, readTerrain);
        if (error.empty())
        {
            scene.terrain = std::move(read.front());
        }
        return error;
    }
    return "unknown kind " + inQuotes(kind);
}

} // namespace

Reading read(std::string_view text)
{
    if (text.starts_with("\xEF\xBB\xBF")) // a marca que alguns editores poem no comeco
    {
        text.remove_prefix(3);
    }

    Reading          result;
    std::vector<int> objectLines; // para dizer onde esta um material que nao existe
    bool             started = false;
    int              terrainLine = 0;     // onde ele esta, enquanto podem vir fileiras
    const auto       fewRows = [&] {
        return terrainLine > 0 && result.scene.terrain.rows < 2 ? "line " + std::to_string(terrainLine) + ": a terrain needs 2 or more rows below it"
                                                                : std::string{};
    };
    for (int number = 1; !text.empty(); ++number)
    {
        std::string_view line = text.substr(0, text.find('\n'));
        text.remove_prefix(std::min(text.size(), line.size() + 1));
        line = line.substr(0, line.find('#'));

        const std::string_view kind = nextWord(line);
        if (kind.empty())
        {
            continue;
        }
        std::string error;
        if (!started)
        {
            started = kind == "scene" && nextWord(line) == "1" && nextWord(line).empty();
            error = started ? "" : "expected 'scene 1' first";
        }
        else if (kind == "row")
        {
            error = terrainLine > 0 ? readRow(line, result.scene.terrain) : "'row' must come right below its terrain";
        }
        else
        {
            if (std::string missing = fewRows(); !missing.empty())
            {
                return { {}, std::move(missing) };
            }
            error = readLine(kind, line, result.scene);
            terrainLine = kind == "terrain" ? number : 0;
            objectLines.resize(result.scene.objects.size(), number);
        }
        if (!error.empty())
        {
            return { {}, "line " + std::to_string(number) + ": " + error };
        }
    }
    if (!started)
    {
        return { {}, "empty: expected 'scene 1' first" };
    }
    if (std::string missing = fewRows(); !missing.empty())
    {
        return { {}, std::move(missing) };
    }
    // So agora: o material pode vir depois do objeto.
    for (std::size_t i = 0; i < objectLines.size(); ++i)
    {
        const std::string& material = result.scene.objects[i].material;
        if (!material.empty() && !hasMaterial(result.scene.materials, material))
        {
            return { {}, "line " + std::to_string(objectLines[i]) + ": unknown material " + inQuotes(material) };
        }
    }
    return result;
}

Reading readFile(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        return { {}, path.string() + ": could not open" };
    }
    const std::string text{ std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>() };
    Reading           result = read(text);
    if (!result)
    {
        result.error = path.string() + ": " + result.error;
    }
    return result;
}

} // namespace cengine::scene3d
