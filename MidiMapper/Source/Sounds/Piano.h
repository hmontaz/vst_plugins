#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

class Piano
{
public:
    static juce::ADSR::Parameters envelopeParameters() noexcept { return { 0.003f, 1.8f, 0.08f, 0.25f }; }

    void reset(double sampleRate) noexcept
    {
        brightness = 1.0;
        decay = std::exp(-1.0 / (sampleRate * 0.45));
    }

    double nextSample(double phase, float) noexcept
    {
        const auto wave = 0.65 * std::sin(phase) + 0.23 * brightness * std::sin(phase * 2.0)
                        + 0.12 * brightness * std::sin(phase * 3.0);
        brightness *= decay;
        return wave;
    }

private:
    double brightness = 0.0;
    double decay = 1.0;
};
