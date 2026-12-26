#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <vector>

enum class SoundPreset
{
    none,
    electricPiano,
    hollowPad,
    piano,
    sweepPad,
    churchOrgan,
    rockOrgan,
    string,
    brass
};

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
struct Settings
{
    bool latchEnabled = false;
    bool monitorEnabled = false;
    int windowWidth = 0;
    int windowHeight = 0;
    SoundPreset sound = SoundPreset::none;
    bool inputMonitorEnabled = false;
};

juce::MemoryBlock serialize(const std::vector<NoteMapping>& mappings, const Settings& settings);
juce::Result deserialize(const void* data, int size, std::vector<NoteMapping>& mappings, Settings& settings);
}
