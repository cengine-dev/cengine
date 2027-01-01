// O corpo do `Profiler`, incluido so pelo `EngineManager.cpp`. Nao e um `.cpp` de proposito: os jogos antigos listam os
// arquivos do nucleo a mao, e um a mais quebraria a ligacao de todos.

#include <cengine/core/Profiler.hpp>

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <numeric>
#include <utility>

namespace cengine::core {
namespace {

constexpr double kBudget = 1000.0 / 60.0; // um quadro a 60 por segundo, em ms

/// O valor abaixo do qual esta a fracao `part` dos quadros.
double quantile(const std::vector<float>& sorted, const double part)
{
    return sorted.empty() ? 0.0 : sorted[static_cast<std::size_t>(part * static_cast<double>(sorted.size() - 1) + 0.5)];
}

/// `calls` zero: a ultima coluna fica vazia.
std::string row(const std::string& name, std::vector<float> values, const std::size_t frames, const std::uint64_t calls = 0)
{
    values.resize(frames, 0.0f); // quem so apareceu em parte dos quadros custou zero nos outros
    const double mean = values.empty() ? 0.0 : std::accumulate(values.begin(), values.end(), 0.0) / static_cast<double>(values.size());
    const double total = mean * static_cast<double>(values.size());
    std::sort(values.begin(), values.end());
    char text[192];
    std::snprintf(text, sizeof text, "%-32s %10.3f %10.3f %10.3f %10.3f %10.3f\n", name.c_str(), mean, quantile(values, 0.5),
                  quantile(values, 0.95), quantile(values, 0.99), values.empty() ? 0.0 : static_cast<double>(values.back()));
    std::string line = text;
    if (calls > 0)
    {
        std::snprintf(text, sizeof text, " %10.3f", total / static_cast<double>(calls));
        line.insert(line.size() - 1, text);
    }
    return line;
}

std::string header(const char* title, const char* last = "")
{
    char text[192];
    std::snprintf(text, sizeof text, "\n%-32s %10s %10s %10s %10s %10s%s\n", title, "media", "p50", "p95", "p99", "pior", last);
    return text;
}

} // namespace

Profiler& profiler()
{
    static Profiler one;
    return one;
}

void Profiler::start(ProfileSettings settings)
{
    m_settings = std::move(settings);
    m_thread = std::this_thread::get_id();
    m_entries.clear();
    m_totals.clear();
    m_open = -1;
    m_elapsed = Seconds{ 0.0 };
    m_on = true;
}

bool Profiler::finished() const
{
    return m_on && m_settings.length > Seconds{ 0.0 } && m_elapsed >= m_settings.warmup + m_settings.length - Seconds{ 1e-9 }; // a soma dos quadros arredonda
}

int Profiler::find(const std::string_view name, const Kind kind, const int parent)
{
    for (std::size_t i = 0; i < m_entries.size(); ++i)
    {
        if (m_entries[i].parent == parent && m_entries[i].kind == kind && m_entries[i].name == name)
        {
            return static_cast<int>(i);
        }
    }
    m_entries.push_back({ .name = std::string(name), .kind = kind, .parent = parent });
    return static_cast<int>(m_entries.size()) - 1;
}

int Profiler::enter(const std::string_view name)
{
    if (std::this_thread::get_id() != m_thread)
    {
        return -1;
    }
    return m_open = find(name, Kind::Scope, m_open);
}

void Profiler::leave(const int which, const double milliseconds)
{
    // Ligado de novo com um trecho aberto, a lista e outra.
    if (which == m_open)
    {
        m_entries[static_cast<std::size_t>(which)].now += milliseconds;
        ++m_entries[static_cast<std::size_t>(which)].calls;
        m_open = m_entries[static_cast<std::size_t>(which)].parent;
    }
}

void Profiler::time(const std::string_view name, const double milliseconds)
{
    if (m_on && std::this_thread::get_id() == m_thread)
    {
        m_entries[static_cast<std::size_t>(find(name, Kind::Time, -1))].now += milliseconds;
    }
}

void Profiler::count(const std::string_view name, const double amount)
{
    if (m_on && std::this_thread::get_id() == m_thread)
    {
        m_entries[static_cast<std::size_t>(find(name, Kind::Count, -1))].now += amount;
    }
}

void Profiler::endFrame(const Seconds total)
{
    if (!m_on)
    {
        return;
    }
    m_elapsed += total;
    const bool counts = m_elapsed > m_settings.warmup && !m_entries.empty();
    for (Entry& e: m_entries)
    {
        if (counts)
        {
            e.frames.resize(m_totals.size(), 0.0f);
            e.frames.push_back(static_cast<float>(e.now));
        }
        else
        {
            e.calls = 0;
        }
        e.now = 0.0;
    }
    if (counts)
    {
        m_totals.push_back(static_cast<float>(total.count() * 1000.0));
    }
}

void Profiler::branch(std::string& out, const int parent, const int depth) const
{
    for (std::size_t i = 0; i < m_entries.size(); ++i)
    {
        const Entry& e = m_entries[i];
        if (e.kind == Kind::Scope && e.parent == parent)
        {
            out += row(std::string(static_cast<std::size_t>(depth) * 2, ' ') + e.name, e.frames, m_totals.size(), e.calls);
            branch(out, static_cast<int>(i), depth + 1);
        }
    }
}

std::string Profiler::report() const
{
    const auto  late = std::count_if(m_totals.begin(), m_totals.end(), [](const float t) { return t > kBudget; });
    const double seconds = std::accumulate(m_totals.begin(), m_totals.end(), 0.0) / 1000.0;
    char         text[192];
    std::snprintf(text, sizeof text, "cengine-profile 1\nquadros %zu, em %.1f s\nacima de %.1f ms: %lld\n", m_totals.size(), seconds,
                  kBudget, static_cast<long long>(late));
    std::string out = text;

    out += header("processador, em ms", "    por vez");
    out += row("quadro", m_totals, m_totals.size());
    branch(out, -1, 1);
    for (const auto& [kind, title]: { std::pair{ Kind::Time, "outros relogios, em ms" }, std::pair{ Kind::Count, "quantidades" } })
    {
        bool first = true;
        for (const Entry& e: m_entries)
        {
            if (e.kind == kind)
            {
                out += first ? header(title) : "";
                out += row(e.name, e.frames, m_totals.size());
                first = false;
            }
        }
    }
    return out;
}

bool Profiler::save() const
{
    std::ofstream file(m_settings.file);
    file << report();
    return static_cast<bool>(file);
}

} // namespace cengine::core
