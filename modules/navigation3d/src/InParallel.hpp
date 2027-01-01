#pragma once

#include <algorithm>
#include <atomic>
#include <exception>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

// Interno: um trabalho de muitas fatias que nao dependem umas das outras, dividido entre os nucleos.

namespace cengine::navigation3d {

/// `work(estado, i)` para cada `i` de zero a `count`, em qualquer ordem, com uma copia de `state` por linha de
/// execucao. So volta quando acaba. O resultado nao pode depender de quantas ha: e por isso que o mapa sai igual
/// em qualquer maquina.
template <class State, class Work>
void inParallel(const int count, const bool worthIt, const State& state, const Work& work)
{
    std::atomic<int>   next = 0;
    std::exception_ptr failed;
    std::atomic<bool>  failing = false;
    const auto         share = [&] {
        try
        {
            State mine = state;
            for (int i = next++; i < count; i = next++)
            {
                work(mine, i);
            }
        }
        catch (...)
        {
            if (!failing.exchange(true))
            {
                failed = std::current_exception();
            }
            next = count;
        }
    };

    constexpr unsigned       kMost = 8; // alem disso quase nao ajuda, e sobra para o resto do jogo
    const unsigned           workers = worthIt ? std::min({ std::thread::hardware_concurrency(), kMost, static_cast<unsigned>(count) }) : 1u;
    std::vector<std::thread> others;
    for (unsigned i = 1; i < workers; ++i)
    {
        try
        {
            others.emplace_back(share);
        }
        catch (const std::system_error&)
        {
            break; // sem mais linhas de execucao, as que ha dao conta
        }
    }
    share();
    for (std::thread& other: others)
    {
        other.join();
    }
    if (failed)
    {
        std::rethrow_exception(failed);
    }
}

} // namespace cengine::navigation3d
