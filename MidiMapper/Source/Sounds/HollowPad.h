#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

class HollowPad
{
public:
    static juce::ADSR::Parameters envelopeParameters() noexcept { return { 0.35f, 0.5f, 0.8f, 0.9f }; }
    static void reset(double) noexcept {}

    static double nextSample(double phase, float modulation) noexcept
    {
        return (0.65 - 0.2 * modulation) * std::sin(phase)
             + 0.25 * std::sin(phase * 3.0)
             + (0.1 + 0.2 * modulation) * std::sin(phase * 5.0);
    }
};
