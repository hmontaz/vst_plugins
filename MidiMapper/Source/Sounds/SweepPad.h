#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

class SweepPad
{
public:
    static juce::ADSR::Parameters envelopeParameters() noexcept { return { 0.25f, 0.5f, 0.8f, 0.8f }; }

    void reset(double sampleRate) noexcept
    {
        lowCoefficient = 1.0 - std::exp(-juce::MathConstants<double>::twoPi * 180.0 / sampleRate);
        highCoefficient = 1.0 - std::exp(-juce::MathConstants<double>::twoPi * 12000.0 / sampleRate);
        filtered = 0.0;
        secondStage = 0.0;
    }

    double nextSample(double phase, float modulation) noexcept
    {
        const auto wave = (std::sin(phase) + 0.5 * std::sin(phase * 2.0) + std::sin(phase * 3.0) / 3.0
                           + 0.25 * std::sin(phase * 4.0) + 0.2 * std::sin(phase * 5.0))
                        / (1.0 + 0.5 + 1.0 / 3.0 + 0.25 + 0.2);
        const auto coefficient = lowCoefficient + (highCoefficient - lowCoefficient) * modulation * modulation;
        filtered += coefficient * (wave - filtered);
        secondStage += coefficient * (filtered - secondStage);
        return secondStage * (1.3 - 0.3 * modulation);
    }

private:
    double lowCoefficient = 0.0;
    double highCoefficient = 0.0;
    double filtered = 0.0;
    double secondStage = 0.0;
};
