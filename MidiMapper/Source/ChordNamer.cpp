#include "ChordNamer.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <initializer_list>

namespace
{
constexpr unsigned int chordMask(std::initializer_list<int> intervals)
{
    unsigned int mask = 0;
    for (const auto interval : intervals)
        mask |= 1u << interval;
    return mask;
}

struct ChordPattern
{
    unsigned int intervals;
    const char* suffix;
};

constexpr ChordPattern patterns[] {
    { chordMask({ 0, 4, 7 }), "" },
    { chordMask({ 0, 3, 7 }), "m" },
    { chordMask({ 0, 3, 6 }), "dim" },
    { chordMask({ 0, 4, 8 }), "aug" },
    { chordMask({ 0, 2, 7 }), "sus2" },
    { chordMask({ 0, 5, 7 }), "sus4" },
    { chordMask({ 0, 7 }), "5" },
    { chordMask({ 0, 4, 7, 9 }), "6" },
    { chordMask({ 0, 3, 7, 9 }), "m6" },
    { chordMask({ 0, 4, 7, 10 }), "7" },
    { chordMask({ 0, 4, 7, 11 }), "maj7" },
    { chordMask({ 0, 3, 7, 10 }), "m7" },
    { chordMask({ 0, 3, 7, 11 }), "m(maj7)" },
    { chordMask({ 0, 3, 6, 10 }), "m7b5" },
    { chordMask({ 0, 3, 6, 9 }), "dim7" },
    { chordMask({ 0, 4, 8, 10 }), "aug7" },
    { chordMask({ 0, 5, 7, 10 }), "7sus4" },
    { chordMask({ 0, 2, 4, 7 }), "add9" },
    { chordMask({ 0, 2, 3, 7 }), "madd9" },
    { chordMask({ 0, 2, 4, 7, 10 }), "9" },
    { chordMask({ 0, 2, 4, 7, 11 }), "maj9" },
    { chordMask({ 0, 2, 3, 7, 10 }), "m9" }
};

juce::String noteName(int note, bool includeOctave)
{
    return juce::MidiMessage::getMidiNoteName(note, true, includeOctave, 4);
}

juce::String noteList(const std::array<bool, 128>& notes, bool includeOctave)
{
    juce::StringArray names;
    std::array<bool, 12> seenPitches {};
    for (int note = 0; note < 128; ++note)
    {
        const auto pitch = static_cast<std::size_t>(note % 12);
        if (notes[static_cast<std::size_t>(note)] && (includeOctave || ! seenPitches[pitch]))
        {
            names.add(noteName(note, includeOctave));
            seenPitches[pitch] = true;
        }
    }
    if (names.size() == 0)
        return {};
    const auto joined = names.joinIntoString(" | ");
    return names.size() == 1 ? joined : "(" + joined + ")";
}
}

juce::String ChordNamer::name(const std::array<bool, 128>& notes)
{
    std::array<bool, 12> pitches {};
    int bass = -1;
    int noteCount = 0;
    for (int note = 0; note < 128; ++note)
        if (notes[static_cast<std::size_t>(note)])
        {
            if (bass < 0)
                bass = note;
            ++noteCount;
            pitches[static_cast<std::size_t>(note % 12)] = true;
        }
    if (noteCount <= 1)
        return noteCount == 0 ? juce::String() : noteName(bass, true);

    // Prefer the bass as root when a pitch set has more than one valid name.
    std::array<bool, 12> triedRoots {};
    for (int note = 0; note < 128; ++note)
    {
        const auto root = note % 12;
        if (! notes[static_cast<std::size_t>(note)] || triedRoots[static_cast<std::size_t>(root)])
            continue;
        triedRoots[static_cast<std::size_t>(root)] = true;
        unsigned int intervals = 0;
        for (int pitch = 0; pitch < 12; ++pitch)
            if (pitches[static_cast<std::size_t>(pitch)])
                intervals |= 1u << ((pitch - root + 12) % 12);
        for (const auto& pattern : patterns)
            if (intervals == pattern.intervals)
            {
                auto result = noteName(root, false) + pattern.suffix;
                if (root != bass % 12)
                    result += "/" + noteName(bass, false);
                return result;
            }
    }
    return noteList(notes, true);
}

juce::String ChordNamer::mappingLabel(const NoteMapping& mapping)
{
    const auto title = mapping.title.trim();
    if (title.isNotEmpty())
        return title;
    const auto input = noteList(mapping.inputNotes, ! mapping.ignoreInputOctave);
    const auto output = name(mapping.outputNotes);
    return (input.isEmpty() ? juce::String("(No input)") : input)
        + " " + juce::String::charToString(static_cast<juce::juce_wchar>(0x25b6)) + " "
        + (output.isEmpty() ? juce::String("(No output)") : output);
}
