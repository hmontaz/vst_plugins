#pragma once

#include "MappingState.h"
#include <juce_audio_basics/juce_audio_basics.h>

class SoundEngine
{
public:
    SoundEngine();
    void prepare(double sampleRate);
    void reset();
    void render(juce::AudioBuffer<float>& audio, const juce::MidiBuffer& midi, SoundPreset preset);

private:
    class Synthesiser : public juce::Synthesiser
    {
    public:
        const std::array<float, 16>& modulationValues() const noexcept { return modulation; }
        void resetControllers() noexcept;
        void observeControllers(const juce::MidiBuffer& midi) noexcept;

    private:
        void observeController(const juce::MidiMessage& message) noexcept;
        void handleMidiEvent(const juce::MidiMessage& message) override;
        std::array<float, 16> modulation {};
    };

    Synthesiser synth;
    SoundPreset currentPreset = SoundPreset::none;
};
