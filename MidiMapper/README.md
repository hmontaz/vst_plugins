# MIDI Mapper

A JUCE VST3 MIDI effect that maps input notes to output chords. Mappings are
saved with the DAW project; each plugin instance has its own mappings.

The keyboard displays notes from all 16 MIDI channels. Use the arrows at its
edges to scroll across the full MIDI note range. Add a mapping or use Edit on a
list row to choose input notes and an output chord. Click keys or use Learn to
select notes; Clear removes the selection. Only one keyboard learns at a time.
Add starts both sides with the MIDI notes currently held, if any.
Choose an input channel or Any, and an output channel or Same as input. A title
is optional; otherwise the list shows the lowest input note. Save commits the
draft, and Cancel discards it. Incomplete mappings are saved but not used.
Ignore octave, off by default, matches selected input pitches in every octave
without transposing the output chord. Existing projects retain exact-note matching.
Outside edit mode, the output keyboard shows the MIDI notes currently sent.

The first complete matching mapping plays its output chord with the input
velocity. The list selects the most recently triggered mapping, or clears the
selection when an input note has no match. Its Edit button appears only while
that row is selected. Unmatched notes are ignored; other MIDI
messages pass through. Shared output notes remain on until their last input is
released. During editing, MIDI
notes pass through unchanged. Entering edit mode, saving, deleting, or changing
map order sends all-sound-off on all 16 channels. The keyboard monitors poll at
30 Hz, so short notes may not appear in normal mode. Sustain pedal state is
passed through but is not visualized.
Drag the bottom-right corner to resize the window; the keyboard keeps its height.

The Learn and Clear icons are SVG files in `Assets`. Edit them and rebuild the
plugin to update their appearance. Hover over either icon to see its tooltip.

## Build on Windows

Install Visual Studio 2022 with the **Desktop development with C++** workload,
including CMake tools, and obtain JUCE. The default JUCE path is
`..\..\vst_dev\JUCE` relative to this project, matching the local workspace;
override it if needed:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DJUCE_PATH="E:\path\to\JUCE"
cmake --build build --config Release --target MidiMapper_VST3 MidiMapperTests
ctest --test-dir build -C Release --output-on-failure
```

The VST3 bundle is in `build\MidiMapper_artefacts\Release\VST3`. Copy the
`MIDI Mapper.vst3` folder to a VST3 scan location, such as
`C:\Program Files\Common Files\VST3`, or configure your host to scan the build
folder. Rescan plugins in the host, insert the plugin on a MIDI track, and route
MIDI input to it. A MIDI effect does not make sound: route its MIDI output to an
instrument to hear it. Host support and routing for VST3 MIDI effects vary.

JUCE is separately licensed; review its current licensing terms before
distributing a plugin built with it.
