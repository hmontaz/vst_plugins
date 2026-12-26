#pragma once

namespace EditorMessages
{
// Control tooltips.
inline constexpr auto latchTooltip = "Hold the input until the same note is pressed again or another note is pressed";
inline constexpr auto monitorTooltip = "Audition a mapping's output chord when selected";
inline constexpr auto inputMonitorTooltip = "Play and output incoming notes without applying mappings";
inline constexpr auto addTooltip = "Add a mapping";
inline constexpr auto deleteTooltip = "Delete the selected mapping";
inline constexpr auto upTooltip = "Move the selected mapping up";
inline constexpr auto downTooltip = "Move the selected mapping down";
inline constexpr auto inputLearnTooltip = "Learn incoming notes";
inline constexpr auto inputClearTooltip = "Clear selected notes";
inline constexpr auto outputLearnTooltip = "Learn output notes";
inline constexpr auto outputClearTooltip = "Clear output notes";
inline constexpr auto soundTooltip = "Choose or scroll through sounds; None is MIDI only";

// Status bar confirmations.
inline constexpr auto mappingSaved = "Mapping saved";
inline constexpr auto editCancelled = "Edit cancelled";
inline constexpr auto mappingDeleted = "Mapping deleted";
inline constexpr auto mappingMovedUp = "Mapping moved up";
inline constexpr auto mappingMovedDown = "Mapping moved down";
inline constexpr auto inputCleared = "Input selection cleared";
inline constexpr auto outputCleared = "Output selection cleared";
inline constexpr auto latchEnabled = "Latch enabled";
inline constexpr auto latchDisabled = "Latch disabled";
inline constexpr auto monitorEnabled = "Mapping monitor enabled";
inline constexpr auto monitorDisabled = "Mapping monitor disabled";
inline constexpr auto inputMonitorEnabled = "Input monitor enabled";
inline constexpr auto inputMonitorDisabled = "Input monitor disabled";

// Status bar errors remain visible until the next edit begins.
inline constexpr auto mappingsChanged = "Mappings changed; select a row again.";
inline constexpr auto draftDiscarded = "Mappings changed; draft discarded.";
inline constexpr auto mappingMissing = "Mapping no longer exists; draft discarded.";
}
