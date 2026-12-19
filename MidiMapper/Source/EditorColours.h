#pragma once

#include <juce_graphics/juce_graphics.h>

namespace EditorColours
{
// Application-defined colours use 0xAARRGGBB; AA controls opacity.
// Unspecified component colours come from JUCE, and icon colours are in the SVG assets.

// Editor and status bar backgrounds, edit border, icon buttons, and selected mapping rows.
inline const juce::Colour background { 0xff20242c };
inline const juce::Colour statusBackground { 0xff292f38 };
inline const juce::Colour controlBackground { 0xff343b48 };
inline const juce::Colour buttonHover { 0x40ffffff };
inline const juce::Colour selection { 0xff246a94 };
inline const juce::Colour editModeBorder { 0xff55c5ff };

// Headings and labels, subtitles and version, status messages, and empty title text.
inline const juce::Colour text { 0xffffffff };
inline const juce::Colour secondaryText { 0xffb6c1ce };
inline const juce::Colour statusText { 0xffaebac7 };
inline const juce::Colour statusErrorText { 0xffe0b879 };
inline const juce::Colour placeholderText { 0xff808080 };

// Full-key highlights for active notes and hover on each keyboard.
// During editing, the active highlights also show selected draft notes.
inline const juce::Colour inputKeyDown { 0xff91dba1 };
inline const juce::Colour inputKeyHover { 0x80a8efb5 };
inline const juce::Colour outputKeyDown { 0xffffdc45 };
inline const juce::Colour outputKeyHover { 0x80fff0aa };

// Circles above the keyboards preview the selected mapping outside edit mode.
// Input markers include matching octaves when Ignore octave is enabled.
inline const juce::Colour inputKeyPreview { 0xff91dba1 };
inline const juce::Colour outputKeyPreview { 0xffffdc45 };
}
