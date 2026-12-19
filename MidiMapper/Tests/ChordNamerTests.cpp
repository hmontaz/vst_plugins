#include "TestSupport.h"
#include "../Source/ChordNamer.h"
#include <initializer_list>

void runChordNamerTests(TestContext& check)
{
    {
        const auto notes = [](std::initializer_list<int> selected)
        {
            std::array<bool, 128> result {};
            for (const int note : selected)
                result[static_cast<std::size_t>(note)] = true;
            return result;
        };
        check(ChordNamer::name(notes({})).isEmpty()
                  && ChordNamer::name(notes({43})) == "G2",
              "Chord names must handle empty and single-note selections");
        check(ChordNamer::name(notes({55, 59, 62})) == "G"
                  && ChordNamer::name(notes({55, 58, 62})) == "Gm"
                  && ChordNamer::name(notes({55, 59, 62, 65})) == "G7"
                  && ChordNamer::name(notes({60, 64, 67, 71, 74})) == "Cmaj9",
              "Chord names must identify common major, minor, seventh, and extended chords");
        check(ChordNamer::name(notes({60, 63, 66})) == "Cdim"
                  && ChordNamer::name(notes({60, 65, 67})) == "Csus4"
                  && ChordNamer::name(notes({60, 63, 66, 70})) == "Cm7b5"
                  && ChordNamer::name(notes({60, 62, 64, 67, 70})) == "C9"
                  && ChordNamer::name(notes({49, 53, 56})) == "C#",
              "Chord names must handle diminished, suspended, extended, and sharp-root chords");
        check(ChordNamer::name(notes({64, 67, 72})) == "C/E"
                  && ChordNamer::name(notes({59, 62, 65, 67})) == "G7/B"
                  && ChordNamer::name(notes({60, 64, 67, 72})) == "C",
              "Chord names must account for inversions and duplicate octaves");
        check(ChordNamer::name(notes({60, 61})) == "(C4 | C#4)"
                  && ChordNamer::name(notes({60, 72})) == "(C4 | C5)",
              "Unrecognized note sets must retain their individual notes and octaves");

        NoteMapping mapping;
        mapping.inputNotes = notes({43});
        mapping.outputNotes = notes({55, 59, 62, 65});
        mapping.inputChannel = 2;
        const auto triangle = juce::String::charToString(static_cast<juce::juce_wchar>(0x25b6));
        check(ChordNamer::mappingLabel(mapping) == "G2 " + triangle + " G7",
              "Mapping labels must show input and output without the channel column");
        mapping.ignoreInputOctave = true;
        check(ChordNamer::mappingLabel(mapping) == "G " + triangle + " G7",
              "Ignoring octave must omit the octave from a single input note");
        mapping.ignoreInputOctave = false;
        mapping.inputNotes = notes({43, 50, 55});
        check(ChordNamer::mappingLabel(mapping) == "(G2 | D3 | G3) " + triangle + " G7",
              "Alternative input notes must be listed individually with their octaves");
        mapping.ignoreInputOctave = true;
        check(ChordNamer::mappingLabel(mapping) == "(G | D) " + triangle + " G7",
              "Ignoring octave must omit octave numbers and duplicate input pitches");
        mapping.inputNotes.fill(false);
        mapping.outputNotes.fill(false);
        check(ChordNamer::mappingLabel(mapping) == "(No input) " + triangle + " (No output)",
              "Incomplete mappings must describe their missing sides");
        mapping.title = "  My chord  ";
        check(ChordNamer::mappingLabel(mapping) == "My chord",
              "A custom title must replace the generated mapping label");
    }
}
