# MIDI Mapper

A JUCE VST3 instrument that maps input notes to output chords. It outputs MIDI
and can also play the chords using a built-in sound. Mappings are
saved with the DAW project; each plugin instance has its own mappings.

Choose **None**, **Brass**, **Church Organ**, **Electric Piano**, **Hollow Pad**,
**Piano**, **Rock Organ**, **String**, or **Sweep Pad** from the Sound menu above MIDI
Input. Piano is the default for new instances. None outputs silent audio and
remains the default when loading older projects without a saved sound. The other
choices use a simple polyphonic synthesizer, not sampled instruments. The
selected sound is saved with the project. Changing sounds stops the current
built-in voices; play a new note to hear the new sound. MIDI output is unchanged.
Scroll over the Sound menu to move through the choices.
The synth follows the mapped MIDI, including edit-mode passthrough, Latch,
Monitor, pitch bend, sustain pedal, and all-sound-off messages.
The modulation wheel (MIDI CC 1) changes Brass, Hollow Pad, and String harmonic
brightness, and sweeps Sweep Pad's low-pass filter. Controllers affect voices
on the same MIDI channel as the output notes; other MIDI messages remain unchanged.
Projects saved with the removed Warm Pad sound load Sweep Pad instead.
Each built-in sound has its own class in `Source\Sounds`; voice and MIDI handling
are shared in `Source\SoundEngine.cpp`.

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

The speaker button next to the mapping list enables mapping monitor: clicking a
mapping or selecting it with the keyboard plays its output chord briefly.
MIDI-driven selection does not audition.
Mapping monitor is saved with the project and defaults to off for older projects.
An audition uses the mapping's output channel, or its input channel when output
is set to Same as input; if both are unrestricted, it uses channel 1.
The duration and velocity can be changed in `Source\MonitorSettings.h` and
require rebuilding the plugin.

The speaker button beside the Sound menu enables input monitor. Incoming notes
play the selected sound and pass through as MIDI without applying mappings or
Latch. Mapping monitor remains independently available. Switching input monitor
on or off stops currently sounding notes. Input monitor defaults to on for new
instances and older projects without mappings, and off for older projects with
mappings. Its state is saved with the project and stays as chosen when mappings
are added or removed; turn it off to use mappings. It cannot be changed while
editing a mapping.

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

The mapping action, Learn, Clear, Latch and Monitor icons are SVG files in
`Assets`. Edit them and rebuild the plugin to update their appearance. Hover
over an icon to see its tooltip.
Application-defined editor colours are collected in `Source\EditorColours.h`.
Editor dimensions and font sizes are collected in `Source\EditorSizes.h`.
Status bar messages and tooltips are collected in `Source\EditorMessages.h`.

## Build on Windows

Install Visual Studio 2022 with the **Desktop development with C++** workload,
including CMake tools, and obtain JUCE. The default JUCE path is
`..\..\vst_dev\JUCE` relative to this project, matching the local workspace.
From the `MidiMapper` directory, choose a preset for the desired architecture:

```powershell
cmake --preset windows-x64
cmake --build --preset windows-x64

cmake --preset windows-x86
cmake --build --preset windows-x86
```

Pass `-DJUCE_PATH="E:\path\to\JUCE"` to the configure command if needed.
The same presets can be selected in VS Code's CMake Tools. To build and run
tests, use `cmake --build --preset windows-x64 --target MidiMapperTests` and
`ctest --test-dir build\x64-sounds -C Release --output-on-failure` (or use
`windows-x86` and `build` for 32-bit).

The test runner registers separate processor, editor, colour, chord-naming, and sound suites.

The 64-bit VST3 bundle is in `build\x64-sounds\MidiMapper_artefacts\Release\VST3`;
the 32-bit bundle is in `build\MidiMapper_artefacts\Release\VST3`. Copy the
`MIDI Mapper.vst3` folder to a VST3 scan location, such as
`C:\Program Files\Common Files\VST3`, or configure your host to scan the build
folder. Rescan plugins in the host, insert MIDI Mapper as an instrument, and
route MIDI input to it. Select a built-in sound, or route its MIDI output to
another instrument to hear it.
Host support for routing MIDI output from VST3 instruments varies; some hosts
may not expose it. Existing projects may require rescanning or re-inserting the
plugin after its change from a MIDI effect to an instrument; back up projects
before upgrading.

JUCE is separately licensed; review its current licensing terms before
distributing a plugin built with it.
