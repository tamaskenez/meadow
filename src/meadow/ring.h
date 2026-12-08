#pragma once

#include <cstddef>
#include <utility>
#include <vector>

// Preallocated vector filling up and wrapping over, replacing old values in a circular manner when pushing items into
// it, keeping the last N items.
// Note that this class is only a plan, wasn't used in production. Has tests but functionality is missing.
template<class T, std::size_t N>
    requires(N > 0)
class SaturatingRingVector
{
public:
    using vector_type = std::vector<T>;
    using reference = typename vector_type::reference;

    SaturatingRingVector()
    {
        vs.reserve(N);
    }
    void push_back(const T& x)
    {
        if (vs.size() < N) {
            vs.push_back(x);
        } else {
            vs[push_head] = x;
        }
        push_head = (push_head + 1) % N;
    }
    void push_back(T&& x)
    {
        if (vs.size() < N) {
            vs.push_back(std::move(x));
        } else {
            vs[push_head] = std::move(x);
        }
        push_head = (push_head + 1) % N;
    }
    template<class... Args>
    reference emplace_back(Args&&... args)
    {
        if (vs.size() < N) {
            vs.emplace_back(std::forward<Args>(args)...);
        } else {
            vs[push_head] = T(std::forward<Args>(args)...);
        }
        const auto push_head_before = push_head;
        push_head = (push_head + 1) % N;
        return vs[push_head_before];
    }

private:
    vector_type vs;
    std::size_t push_head = 0;
};
