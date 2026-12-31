#include <cengine/input/Keyboard.hpp>

#include <algorithm>
#include <iterator>
#include <optional>

namespace cengine::input {
namespace {

/// O lugar de uma letra ou de um numero no estado segurado.
std::optional<size_t> placeOf(const char key)
{
    if (key >= '0' && key <= '9')
    {
        return static_cast<size_t>(key - '0');
    }
    const char lower = key >= 'A' && key <= 'Z' ? static_cast<char>(key - 'A' + 'a') : key;
    if (lower >= 'a' && lower <= 'z')
    {
        return static_cast<size_t>(lower - 'a') + 10;
    }
    return std::nullopt;
}

float axis(const bool back, const bool forward)
{
    return back == forward ? 0.0f : forward ? 1.0f : -1.0f; // nenhuma, ou as duas: parado
}

} // namespace

void Keyboard::pushKey(const KeyEvent event)
{
    if (m_queue.size() >= kQueueMax)
    {
        ++m_dropped; // fila cheia: o evento novo cai (ver kQueueMax) — e isso APARECE
        return;
    }

    m_queue.push_back(event);
}

void Keyboard::pushHeldKey(const Key key, const bool held)
{
    m_held[static_cast<size_t>(key)] = held;
}

void Keyboard::pushHeldKey(const char key, const bool held)
{
    if (const auto place = placeOf(key))
    {
        m_heldChars[*place] = held;
    }
}

void Keyboard::clearHeldKeys()
{
    std::fill(std::begin(m_held), std::end(m_held), false);
    std::fill(std::begin(m_heldChars), std::end(m_heldChars), false);
}

KeyEvent Keyboard::readKey()
{
    if (m_queue.empty())
    {
        return {};
    }

    const KeyEvent event = m_queue.front();
    m_queue.erase(m_queue.begin());
    return event;
}

bool Keyboard::isHeld(const Key key) const
{
    return m_held[static_cast<size_t>(key)];
}

bool Keyboard::isHeld(const char key) const
{
    const auto place = placeOf(key);
    return place && m_heldChars[*place];
}

float Keyboard::heldAxis(const Key negative, const Key positive) const { return axis(isHeld(negative), isHeld(positive)); }

float Keyboard::heldAxis(const char negative, const char positive) const { return axis(isHeld(negative), isHeld(positive)); }

} // namespace cengine::input
