#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <vector>

struct NoteMapping
{
    juce::String title;
    int inputChannel = 0;
    int outputChannel = 0;
    bool ignoreInputOctave = false;
    std::array<bool, 128> inputNotes {};
    std::array<bool, 128> outputNotes {};

    bool isComplete() const noexcept;
    bool matchesInputNote(int note) const noexcept;
};

namespace MappingState
{
juce::MemoryBlock serialize(const std::vector<NoteMapping>& mappings, bool latchEnabled);
juce::Result deserialize(const void* data, int size, std::vector<NoteMapping>& mappings, bool& latchEnabled);
}
