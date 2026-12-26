#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

class ChurchOrgan
{
public:
    static juce::ADSR::Parameters envelopeParameters() noexcept { return { 0.04f, 0.08f, 0.95f, 0.18f }; }
    static void reset(double) noexcept {}

    static double nextSample(double phase, float) noexcept
    {
        return 0.55 * std::sin(phase) + 0.25 * std::sin(phase * 2.0)
             + 0.12 * std::sin(phase * 3.0) + 0.08 * std::sin(phase * 4.0);
    }
};
