#pragma once

#include "MappingState.h"

class ChordNamer
{
public:
    // Returns a chord name, an individual-note list for unknown sets, or an empty string.
    static juce::String name(const std::array<bool, 128>& notes);
    // Uses the custom title when present; otherwise formats input alternatives and output.
    static juce::String mappingLabel(const NoteMapping& mapping);
};
