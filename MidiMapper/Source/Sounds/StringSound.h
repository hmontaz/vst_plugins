#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

class StringSound
{
public:
    static juce::ADSR::Parameters envelopeParameters() noexcept { return { 0.12f, 0.35f, 0.85f, 0.55f }; }

    void reset(double sampleRate) noexcept
    {
        tremoloPhase = 0.0;
        tremoloDelta = juce::MathConstants<double>::twoPi * 4.7 / sampleRate;
    }

    double nextSample(double phase, float modulation) noexcept
    {
        const auto wave = (0.64 - 0.19 * modulation) * std::sin(phase)
                        + (0.2 + 0.05 * modulation) * std::sin(phase * 2.0)
                        + (0.11 + 0.07 * modulation) * std::sin(phase * 3.0)
                        + (0.05 + 0.07 * modulation) * std::sin(phase * 4.0);
        const auto tremolo = 0.96 + 0.04 * std::sin(tremoloPhase);
        tremoloPhase += tremoloDelta;
        if (tremoloPhase >= juce::MathConstants<double>::twoPi)
            tremoloPhase -= juce::MathConstants<double>::twoPi;
        return wave * tremolo;
    }

private:
    double tremoloPhase = 0.0;
    double tremoloDelta = 0.0;
};
