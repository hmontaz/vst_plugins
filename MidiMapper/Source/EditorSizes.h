#pragma once

#include <juce_graphics/juce_graphics.h>

namespace EditorSizes
{
// Window dimensions and limits, in pixels.
inline constexpr int minWidth = 820;
inline constexpr int minHeight = 420;
inline constexpr int maxWidth = 1470;
inline constexpr int initialWidth = 1100;
inline constexpr int initialHeight = 460;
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
inline const juce::Rectangle<int> inputHeading { 20, 15, 0, 30 };
inline const juce::Rectangle<int> inputSubtitle { 20, 45, 0, 22 };
inline const juce::Rectangle<int> outputHeading { 20, 165, 0, 30 };
inline const juce::Rectangle<int> latchButton { -184, 15, 40, 40 };
inline const juce::Rectangle<int> monitorButton { -184, 165, 40, 40 };
inline const juce::Rectangle<int> inputLearnButton { -88, 15, 40, 40 };
inline const juce::Rectangle<int> inputClearButton { -40, 15, 40, 40 };
inline const juce::Rectangle<int> outputLearnButton { -88, 165, 40, 40 };
inline const juce::Rectangle<int> outputClearButton { -40, 165, 40, 40 };
inline const juce::Rectangle<int> inputKeyboard { 20, 80, 0, 80 };
inline const juce::Rectangle<int> outputKeyboard { 20, 215, 0, 80 };

// Mapping editor controls.
inline const juce::Rectangle<int> titleLabel { 20, 300, 120, 24 };
inline const juce::Rectangle<int> titleEditor { 140, 300, 230, 24 };
inline const juce::Rectangle<int> inputChannelLabel { 20, 328, 120, 24 };
inline const juce::Rectangle<int> inputChannel { 140, 328, 150, 24 };
inline const juce::Rectangle<int> ignoreOctave { 300, 328, 150, 24 };
inline const juce::Rectangle<int> outputChannelLabel { 20, 356, 120, 24 };
inline const juce::Rectangle<int> outputChannel { 140, 356, 150, 24 };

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
inline const juce::Rectangle<int> addButton { 0, 45, 55, 26 };
inline const juce::Rectangle<int> deleteButton { 59, 45, 65, 26 };
inline const juce::Rectangle<int> upButton { 128, 45, 65, 26 };
inline const juce::Rectangle<int> downButton { 197, 45, 73, 26 };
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
