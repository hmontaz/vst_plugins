#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

class RockOrgan
{
public:
    static juce::ADSR::Parameters envelopeParameters() noexcept { return { 0.006f, 0.04f, 0.95f, 0.1f }; }
    static void reset(double) noexcept {}

    static double nextSample(double phase, float) noexcept
    {
        const auto drawbars = 0.45 * std::sin(phase) + 0.3 * std::sin(phase * 2.0)
                            + 0.15 * std::sin(phase * 3.0) + 0.1 * std::sin(phase * 4.0);
        return std::tanh(2.0 * drawbars) / 0.9640275800758169;
    }
};
