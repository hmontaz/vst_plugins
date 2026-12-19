# MIDI Mapper

A JUCE VST3 MIDI effect that maps input notes to output chords. Mappings are
saved with the DAW project; each plugin instance has its own mappings.

The keyboard displays notes from all 16 MIDI channels. Use the arrows at either
keyboard's edges to scroll both across the full MIDI note range. Add a mapping or use Edit on a
list row to choose input notes and an output chord. Click keys or use Learn to
select notes; Clear removes the selection. A coloured border indicates edit mode.
Only one keyboard learns at a time.
Add starts both sides with the MIDI notes currently held, if any.
Choose an input channel or Any, and an output channel or Same as input. A title
is optional; otherwise the list shows input notes and the output chord, separated by
a triangle. Multiple input notes are alternatives and appear as `(G2 | D3)`;
Ignore octave omits their octave numbers. Major, minor, diminished, augmented,
suspended, power, sixth, seventh, and common ninth chords are named using sharps.
Inversions use slash notation; ambiguous chords prefer the bass as root.
Unrecognized chords show their individual notes with octaves.
The list does not show the input channel. It previews new and edited mappings
as you change them; Save commits the draft, and Cancel restores the original
row or removes a new draft. Double-clicking another mapping while editing
saves the current draft and opens the other mapping for editing. Incomplete
mappings are saved but not used. The bottom status bar briefly confirms actions
such as saving, cancelling, deleting, reordering, clearing notes and toggling
Latch. Errors remain visible until you begin another edit.
Ignore octave, off by default, matches selected input pitches in every octave
without transposing the output chord. Existing projects retain exact-note matching.
Outside edit mode, the output keyboard shows the MIDI notes currently sent.
When a mapping is selected, circles above both keyboards preview its
input notes and output chord, including matching octaves when Ignore octave is
enabled. These markers are hidden while editing; live notes remain highlighted.

Enable Latch beside MIDI Input to keep a mapped chord playing after its input
note is released. Press the same note on the same channel again to stop it, or
press any other note to stop it and start that note's mapping. An unmatched note
stops the current chord. Latch is global to the plugin instance and is saved in
the project's JSON state; it is disabled for older projects by default. Latch
does not affect edit-mode passthrough.

The speaker button beside Output chord enables Monitor: clicking a mapping or selecting it with the
keyboard plays its output chord briefly. MIDI-driven selection does not audition.
Monitor is saved with the project and defaults to off for older projects.
An audition uses the mapping's output channel, or its input channel when output
is set to Same as input; if both are unrestricted, it uses channel 1.
The duration and velocity can be changed in `Source\MonitorSettings.h` and
require rebuilding the plugin.

The first complete matching mapping plays its output chord with the input
velocity. The list selects the most recently triggered mapping, or clears the
selection when an input note has no match. Its Edit button appears only while
that row is selected. Unmatched notes are ignored; other MIDI
messages pass through. Shared output notes remain on until their last input is
released. During editing, MIDI
notes pass through unchanged. Entering edit mode, saving, deleting, or changing
map order or toggling Latch sends all-sound-off on all 16 channels. The keyboard
monitors poll at 30 Hz, so short notes may not appear in normal mode. Sustain pedal state is
passed through but is not visualized.
Drag the bottom-right corner to resize the window up to twice its initial height;
the keyboards keep their height and the mapping list grows vertically. Window
size is saved with the project.

The Learn, Clear, Latch and Monitor icons are SVG files in `Assets`. Edit them and rebuild the
plugin to update their appearance. Hover over either icon to see its tooltip.
Application-defined editor colours are collected in `Source\EditorColours.h`.
Editor dimensions and font sizes are collected in `Source\EditorSizes.h`.
Status bar messages and tooltips are collected in `Source\EditorMessages.h`.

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

The test runner registers separate processor, editor, colour, and chord-naming suites.

The VST3 bundle is in `build\MidiMapper_artefacts\Release\VST3`. Copy the
`MIDI Mapper.vst3` folder to a VST3 scan location, such as
`C:\Program Files\Common Files\VST3`, or configure your host to scan the build
folder. Rescan plugins in the host, insert the plugin on a MIDI track, and route
MIDI input to it. A MIDI effect does not make sound: route its MIDI output to an
instrument to hear it. Host support and routing for VST3 MIDI effects vary.

JUCE is separately licensed; review its current licensing terms before
distributing a plugin built with it.
