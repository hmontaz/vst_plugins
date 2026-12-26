#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

class Brass
{
public:
    static juce::ADSR::Parameters envelopeParameters() noexcept { return { 0.04f, 0.16f, 0.78f, 0.2f }; }
    static void reset(double) noexcept {}

    static double nextSample(double phase, float modulation) noexcept
    {
        const auto fundamental = std::sin(phase);
        const auto third = std::sin(phase * 3.0);
        const auto triangle = 8.0 / (juce::MathConstants<double>::pi * juce::MathConstants<double>::pi)
                            * (fundamental - third / 9.0 + std::sin(phase * 5.0) / 25.0
                               - std::sin(phase * 7.0) / 49.0);
        const auto harmonics = (0.68 - 0.3 * modulation) * fundamental
                             + (0.2 + 0.07 * modulation) * std::sin(phase * 2.0)
                             + (0.08 + 0.12 * modulation) * third
                             + (0.04 + 0.11 * modulation) * std::sin(phase * 4.0);
        return 0.6 * harmonics + 0.4 * triangle;
    }
};
