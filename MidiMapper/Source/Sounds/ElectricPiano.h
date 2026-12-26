#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

class ElectricPiano
{
public:
    static juce::ADSR::Parameters envelopeParameters() noexcept
    {
        return { 0.005f, 1.2f, 0.25f, 0.3f };
    }

    void reset(double sampleRate) noexcept
    {
        brightness = 1.0f;
        brightnessDecay = std::exp(-1.0f / static_cast<float>(sampleRate * 0.7));
    }

    double nextSample(double phase, float) noexcept
    {
        const auto wave = std::sin(phase + 2.0 * brightness * std::sin(phase * 2.0));
        brightness *= brightnessDecay;
        return wave;
    }

private:
    float brightness = 0.0f;
    float brightnessDecay = 1.0f;
};
