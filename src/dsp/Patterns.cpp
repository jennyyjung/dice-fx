#include "Patterns.h"

#include <cmath>
#include <numbers>

namespace dicefx
{
namespace
{
constexpr double smoothingSeconds = 0.003;

double cycle (double bar, double perBar) { return bar * perBar - std::floor (bar * perBar); }
float gate (bool open) { return open ? 1.0f : 0.0f; }
float wave (double position) { return static_cast<float> (0.5 - 0.5 * std::cos (2.0 * std::numbers::pi * position)); }

// Sixteen steps, one character each: 0 is closed, 9 is fully open.
float steps (const char (&levels)[17], double bar)
{
    const auto index = static_cast<int> (bar * 16.0) & 15;
    return static_cast<float> (levels[index] - '0') / 9.0f;
}
}

const std::array<Pattern, 15> patterns { {
    { "Steady", [] (double) { return 1.0f; } },
    { "Pulse", [] (double bar) { return gate (cycle (bar, 4.0) < 0.5); } },
    { "Offbeat", [] (double bar) { return gate (cycle (bar, 4.0) >= 0.5); } },
    { "Pump", [] (double bar) { return static_cast<float> (std::sqrt (cycle (bar, 4.0))); } },
    { "Pluck", [] (double bar) { return static_cast<float> (std::pow (1.0 - cycle (bar, 4.0), 2.0)); } },
    { "Rise", [] (double bar) { return static_cast<float> (bar); } },
    { "Fall", [] (double bar) { return static_cast<float> (1.0 - bar); } },
    { "Wave", [] (double bar) { return wave (bar); } },
    { "Ripple", [] (double bar) { return wave (bar * 8.0); } },
    { "Stutter", [] (double bar) { return gate (cycle (bar, 8.0) < 0.5); } },
    { "Tresillo", [] (double bar) { return steps ("9999009999009900", bar); } },
    { "Clave", [] (double bar) { return steps ("9009009000909000", bar); } },
    { "Stairs", [] (double bar) { return 0.25f * static_cast<float> (1 + static_cast<int> (bar * 4.0)); } },
    { "Build", [] (double bar) { return gate (cycle (bar, bar < 0.5 ? 4.0 : bar < 0.75 ? 8.0 : 16.0) < 0.5); } },
    { "Broken", [] (double bar) { return steps ("9904490037009520", bar); } },
} };

void PatternPlayer::prepare (double sampleRate) noexcept
{
    coefficient = static_cast<float> (1.0 - std::exp (-1.0 / (smoothingSeconds * sampleRate)));
}
}
