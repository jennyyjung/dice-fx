#pragma once

#include <algorithm>
#include <array>

namespace revrev
{
// The modules that can be moved, in the order of their switches. Dry/Wet always comes last.
enum class Module { time, pitch, feedback, drive, reverb };

using Order = std::array<Module, 5>;

inline constexpr Order standardOrder { Module::time, Module::pitch, Module::feedback, Module::drive, Module::reverb };
inline constexpr int numOrders = 120;

// Saved Live sets store an order as its place in the sorted list of all orders. 0 is the standard one.
constexpr Order orderFromNumber (int number) noexcept
{
    auto order = standardOrder;
    auto choices = numOrders;

    for (auto place = order.begin(); place != order.end(); ++place)
    {
        choices /= static_cast<int> (order.end() - place);
        const auto pick = place + number / choices;
        std::rotate (place, pick, pick + 1);
        number %= choices;
    }

    return order;
}

constexpr int numberFromOrder (const Order& order) noexcept
{
    auto number = 0;
    auto choices = numOrders;

    for (auto place = order.begin(); place != order.end(); ++place)
    {
        choices /= static_cast<int> (order.end() - place);
        number += choices * static_cast<int> (std::count_if (place, order.end(), [place] (Module later) { return later < *place; }));
    }

    return number;
}

// Right after Time, Pitch changes the speed at which Time reads its slices, like tape. Anywhere else it shifts the sound it is given.
constexpr bool isPitchPartOfTime (const Order& order) noexcept
{
    const auto time = std::find (order.begin(), order.end(), Module::time);
    return time + 1 != order.end() && *(time + 1) == Module::pitch;
}
}
