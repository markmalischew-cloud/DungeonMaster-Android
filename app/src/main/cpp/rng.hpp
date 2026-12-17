#pragma once
#include <random>
#include <vector>

namespace game::rng
{
inline std::mt19937 engine{ std::random_device{}() };

inline int Range(int low, int high)
{
    return std::uniform_int_distribution<int>{ low, high }(engine);
}

inline bool Chance(int percent)
{
    return Range(1, 100) <= percent;
}

template <typename T>
const T& Pick(const std::vector<T>& values)
{
    return values[static_cast<std::size_t>(Range(0, static_cast<int>(values.size()) - 1))];
}
} // namespace game::rng
