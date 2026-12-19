#pragma once

namespace EditorMessages
{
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

// Status bar errors remain visible until the next edit begins.
inline constexpr auto mappingsChanged = "Mappings changed; select a row again.";
inline constexpr auto draftDiscarded = "Mappings changed; draft discarded.";
inline constexpr auto mappingMissing = "Mapping no longer exists; draft discarded.";
}
