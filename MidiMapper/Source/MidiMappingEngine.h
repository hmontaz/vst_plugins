#pragma once

#include "MappingStore.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <bitset>
#include <optional>

class MidiMappingEngine
{
public:
    void prepare();
    void reset() noexcept;
    std::optional<int> process(juce::MidiBuffer& midi, const RoutingState& routing, int numSamples,
                               std::optional<int> monitorRequest, std::int64_t monitorDurationSamples);
    int getLatchedInput() const noexcept { return latchedChannel == 0 ? -1 : (latchedChannel - 1) * 128 + latchedNote; }

private:
    struct ActiveInput
    {
        std::bitset<128> outputNotes;
        int outputChannel = 0;
        unsigned int heldCount = 0;
        int mappingIndex = -1;
    };

    void panic(int samplePosition);
    void releaseInput(int channel, int note, int samplePosition);
    void releaseMonitor(int samplePosition);
    void startMonitor(const NoteMapping& mapping, std::int64_t durationSamples);
    void releaseOutput(int channel, int note, int samplePosition);
    void forwardPassthrough(const juce::MidiMessage& message, const juce::MidiMessageMetadata& metadata);

    std::array<std::array<ActiveInput, 128>, 16> activeInputs {};
    std::array<std::array<unsigned int, 128>, 16> passthroughInputs {};
    std::array<std::array<unsigned int, 128>, 16> outputReferences {};
    std::array<std::array<unsigned int, 128>, 16> outputNotesSent {};
    std::bitset<128> monitorNotes;
    std::int64_t monitorRemainingSamples = 0;
    int monitorChannel = 0;
    std::uint64_t appliedPanicGeneration = 0;
    int latchedChannel = 0;
    int latchedNote = -1;
    juce::MidiBuffer outputBuffer;
};
