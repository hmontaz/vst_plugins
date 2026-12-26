#include "SoundEngine.h"
#include "Sounds/Brass.h"
#include "Sounds/ChurchOrgan.h"
#include "Sounds/ElectricPiano.h"
#include "Sounds/HollowPad.h"
#include "Sounds/Piano.h"
#include "Sounds/RockOrgan.h"
#include "Sounds/StringSound.h"
#include "Sounds/SweepPad.h"
#include <cmath>

namespace
{
class Sound final : public juce::SynthesiserSound
{
public:
    bool appliesToNote(int) override { return true; }
    bool appliesToChannel(int) override { return true; }
};

class Voice final : public juce::SynthesiserVoice
{
public:
    explicit Voice(const std::array<float, 16>& modulationValues) : channelModulation(modulationValues) {}

    bool canPlaySound(juce::SynthesiserSound* sound) override
    {
        return dynamic_cast<Sound*>(sound) != nullptr;
    }

    void setPreset(SoundPreset newPreset) noexcept { preset = newPreset; }

    void startNote(int midiNote, float velocity, juce::SynthesiserSound*, int pitchWheel) override
    {
        note = midiNote;
        level = velocity * 0.023f;
        phase = 0.0;
        const auto rate = getSampleRate();
        envelope.setSampleRate(rate);
        modulation.reset(rate, 0.02);
        for (int channel = 1; channel <= 16; ++channel)
            if (isPlayingChannel(channel))
                modulation.setCurrentAndTargetValue(channelModulation[static_cast<std::size_t>(channel - 1)]);
        switch (preset)
        {
            case SoundPreset::electricPiano: prepareSound(electricPiano, rate); break;
            case SoundPreset::hollowPad: prepareSound(hollowPad, rate); break;
            case SoundPreset::piano: prepareSound(piano, rate); break;
            case SoundPreset::sweepPad: prepareSound(sweepPad, rate); break;
            case SoundPreset::churchOrgan: prepareSound(churchOrgan, rate); break;
            case SoundPreset::rockOrgan: prepareSound(rockOrgan, rate); break;
            case SoundPreset::string: prepareSound(stringSound, rate); break;
            case SoundPreset::brass: prepareSound(brass, rate); break;
            case SoundPreset::none: jassertfalse; clearCurrentNote(); return;
        }
        pitchWheelMoved(pitchWheel);
        envelope.noteOn();
    }

    void stopNote(float, bool allowTailOff) override
    {
        if (allowTailOff)
            envelope.noteOff();
        else
        {
            envelope.reset();
            clearCurrentNote();
        }
    }

    void pitchWheelMoved(int value) override
    {
        const auto semitones = 2.0 * (value - 8192) / 8192.0;
        const auto frequency = juce::MidiMessage::getMidiNoteInHertz(note) * std::pow(2.0, semitones / 12.0);
        phaseDelta = juce::MathConstants<double>::twoPi * frequency / getSampleRate();
    }

    void controllerMoved(int controller, int value) override
    {
        if (controller == 1 || controller == 121)
            modulation.setTargetValue(controller == 1 ? static_cast<float>(value) / 127.0f : 0.0f);
    }

    void renderNextBlock(juce::AudioBuffer<float>& output, int startSample, int numSamples) override
    {
        if (! isVoiceActive())
            return;

        switch (preset)
        {
            case SoundPreset::electricPiano: renderSound(electricPiano, output, startSample, numSamples); break;
            case SoundPreset::hollowPad: renderSound(hollowPad, output, startSample, numSamples); break;
            case SoundPreset::piano: renderSound(piano, output, startSample, numSamples); break;
            case SoundPreset::sweepPad: renderSound(sweepPad, output, startSample, numSamples); break;
            case SoundPreset::churchOrgan: renderSound(churchOrgan, output, startSample, numSamples); break;
            case SoundPreset::rockOrgan: renderSound(rockOrgan, output, startSample, numSamples); break;
            case SoundPreset::string: renderSound(stringSound, output, startSample, numSamples); break;
            case SoundPreset::brass: renderSound(brass, output, startSample, numSamples); break;
            case SoundPreset::none: jassertfalse; break;
        }
    }

private:
    template <typename SoundType>
    void prepareSound(SoundType& sound, double sampleRate)
    {
        sound.reset(sampleRate);
        envelope.setParameters(sound.envelopeParameters());
    }

    template <typename SoundType>
    void renderSound(SoundType& sound, juce::AudioBuffer<float>& output, int startSample, int numSamples)
    {
        for (int sample = startSample; sample < startSample + numSamples; ++sample)
        {
            const auto amplitude = envelope.getNextSample() * level;
            const auto wave = sound.nextSample(phase, modulation.getNextValue());
            const auto value = static_cast<float>(wave) * amplitude;
            for (int channel = 0; channel < output.getNumChannels(); ++channel)
                output.addSample(channel, sample, value);

            phase += phaseDelta;
            if (phase >= juce::MathConstants<double>::twoPi)
                phase -= juce::MathConstants<double>::twoPi;
            if (! envelope.isActive())
            {
                clearCurrentNote();
                break;
            }
        }
    }

    juce::ADSR envelope;
    ElectricPiano electricPiano;
    HollowPad hollowPad;
    Piano piano;
    SweepPad sweepPad;
    ChurchOrgan churchOrgan;
    RockOrgan rockOrgan;
    StringSound stringSound;
    Brass brass;
    const std::array<float, 16>& channelModulation;
    juce::SmoothedValue<float> modulation;
    SoundPreset preset = SoundPreset::none;
    int note = 60;
    float level = 0.0f;
    double phase = 0.0;
    double phaseDelta = 0.0;
};
}

SoundEngine::SoundEngine()
{
    synth.addSound(new Sound());
    for (int i = 0; i < 32; ++i)
        synth.addVoice(new Voice(synth.modulationValues()));
    synth.setMinimumRenderingSubdivisionSize(1, true);
}

void SoundEngine::Synthesiser::handleMidiEvent(const juce::MidiMessage& message)
{
    observeController(message);
    if (message.isAllSoundOff())
        allNotesOff(message.getChannel(), false);
    else
        juce::Synthesiser::handleMidiEvent(message);
}

void SoundEngine::Synthesiser::observeController(const juce::MidiMessage& message) noexcept
{
    if (message.isController())
    {
        const auto controller = message.getControllerNumber();
        if (controller == 1 || controller == 121)
            modulation[static_cast<std::size_t>(message.getChannel() - 1)] =
                controller == 1 ? static_cast<float>(message.getControllerValue()) / 127.0f : 0.0f;
    }
}

void SoundEngine::Synthesiser::observeControllers(const juce::MidiBuffer& midi) noexcept
{
    for (const auto event : midi)
        if (event.numBytes == 3 && (event.data[0] & 0xf0) == 0xb0)
            observeController(event.getMessage());
}

void SoundEngine::Synthesiser::resetControllers() noexcept
{
    modulation.fill(0.0f);
}

void SoundEngine::prepare(double sampleRate)
{
    synth.setCurrentPlaybackSampleRate(sampleRate);
    reset();
}

void SoundEngine::reset()
{
    synth.allNotesOff(0, false);
    synth.resetControllers();
    currentPreset = SoundPreset::none;
}

void SoundEngine::render(juce::AudioBuffer<float>& audio, const juce::MidiBuffer& midi, SoundPreset preset)
{
    if (preset != currentPreset)
    {
        synth.allNotesOff(0, false);
        currentPreset = preset;
        for (int i = 0; i < synth.getNumVoices(); ++i)
            static_cast<Voice*>(synth.getVoice(i))->setPreset(preset);
    }
    if (preset != SoundPreset::none && audio.getNumSamples() > 0)
        synth.renderNextBlock(audio, midi, 0, audio.getNumSamples());
    else if (preset == SoundPreset::none && audio.getNumSamples() > 0)
        synth.observeControllers(midi);
}
