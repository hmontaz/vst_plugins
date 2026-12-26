#pragma once

#include <juce_graphics/juce_graphics.h>

namespace EditorSizes
{
// Window dimensions and limits, in pixels.
inline constexpr int minWidth = 820;
inline constexpr int minHeight = 460;
inline constexpr int maxWidth = 1470;
inline constexpr int initialWidth = 1100;
inline constexpr int initialHeight = 500;
inline constexpr int maxHeight = initialHeight * 2;
inline constexpr int editModeBorderThickness = 3;

// Font heights and keyboard drawing dimensions.
inline constexpr float headingFont = 22.0f;
inline constexpr float subtitleFont = 14.0f;
inline constexpr float mappingHeadingFont = 18.0f;
inline constexpr float mappingRowFont = 14.0f;
inline constexpr float statusFont = 12.0f;
inline constexpr float versionFont = 10.0f;
inline constexpr float keyWidth = 15.0f;
inline constexpr float previewDiameter = 5.0f;
inline constexpr float previewTopOffset = 8.0f;
inline constexpr int iconEdgeIndent = 8;
inline constexpr int mappingRowHeight = 28;

// Heading and keyboard positions. Right-aligned controls are relative to contentRight.
inline constexpr int contentRightInset = 320;
inline constexpr int headingRightInset = 330;
inline const juce::Rectangle<int> soundLabel { 20, 11, 60, 32 };
inline const juce::Rectangle<int> soundSelection { 80, 11, 160, 32 };
inline const juce::Rectangle<int> inputMonitorButton { 248, 11, 32, 32 };
inline const juce::Rectangle<int> inputHeading { 20, 55, 0, 30 };
inline const juce::Rectangle<int> inputSubtitle { 20, 85, 0, 22 };
inline const juce::Rectangle<int> outputHeading { 20, 205, 0, 30 };
inline const juce::Rectangle<int> latchButton { -184, 55, 40, 40 };
inline const juce::Rectangle<int> inputLearnButton { -88, 55, 40, 40 };
inline const juce::Rectangle<int> inputClearButton { -40, 55, 40, 40 };
inline const juce::Rectangle<int> outputLearnButton { -88, 205, 40, 40 };
inline const juce::Rectangle<int> outputClearButton { -40, 205, 40, 40 };
inline const juce::Rectangle<int> inputKeyboard { 20, 120, 0, 80 };
inline const juce::Rectangle<int> outputKeyboard { 20, 255, 0, 80 };

// Mapping editor controls.
inline const juce::Rectangle<int> titleLabel { 20, 340, 120, 24 };
inline const juce::Rectangle<int> titleEditor { 140, 340, 230, 24 };
inline const juce::Rectangle<int> inputChannelLabel { 20, 368, 120, 24 };
inline const juce::Rectangle<int> inputChannel { 140, 368, 150, 24 };
inline const juce::Rectangle<int> ignoreOctave { 300, 368, 150, 24 };
inline const juce::Rectangle<int> outputChannelLabel { 20, 396, 120, 24 };
inline const juce::Rectangle<int> outputChannel { 140, 396, 150, 24 };

// Mapping list positions are relative to the list's left edge.
inline constexpr int mappingPanelRightInset = 290;
inline constexpr int mappingListHeightInset = 136;
inline constexpr int mappingButtonsBottomInset = 54;
inline constexpr int mappingTextLeftInset = 8;
inline constexpr int mappingTextRightInset = 70;
inline constexpr int rowEditRightInset = 55;
inline constexpr int rowEditVerticalInset = 2;
inline constexpr int rowEditWidth = 52;
inline const juce::Rectangle<int> mappingHeading { 0, 15, 270, 25 };
inline const juce::Rectangle<int> addButton { 0, 44, 40, 30 };
inline const juce::Rectangle<int> deleteButton { 46, 44, 40, 30 };
inline const juce::Rectangle<int> upButton { 92, 44, 40, 30 };
inline const juce::Rectangle<int> downButton { 138, 44, 40, 30 };
inline const juce::Rectangle<int> monitorButton { 184, 44, 40, 30 };
inline const juce::Rectangle<int> mappingList { 0, 78, 270, 0 };
inline const juce::Rectangle<int> saveButton { 0, 0, 80, 28 };
inline const juce::Rectangle<int> cancelButton { 90, 0, 80, 28 };

// Status bar and version label positions, measured from the window edges.
inline constexpr int statusHeight = 24;
inline constexpr int statusLeftInset = 10;
inline constexpr int statusWidthInset = 120;
inline constexpr int versionRightInset = 92;
inline constexpr int versionBottomInset = 19;
inline const juce::Rectangle<int> versionLabel { 0, 0, 70, 14 };
}
