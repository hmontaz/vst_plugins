#pragma once

#include "PluginProcessor.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <functional>

class MidiMapperEditor final : public juce::AudioProcessorEditor,
                               private juce::Timer,
                               private juce::ListBoxModel
{
public:
    explicit MidiMapperEditor(MidiMapperProcessor&);
    ~MidiMapperEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    class SelectionKeyboard : public juce::MidiKeyboardComponent
    {
    public:
        explicit SelectionKeyboard(juce::MidiKeyboardState& state)
            : MidiKeyboardComponent(state, juce::MidiKeyboardComponent::horizontalKeyboard) {}

        std::function<void(int)> onNoteClicked;
        bool mouseDownOnKey(int note, const juce::MouseEvent& event) override;
        bool mouseDraggedToKey(int note, const juce::MouseEvent& event) override;
    };

    class MappingRow : public juce::Component
    {
    public:
        explicit MappingRow(MidiMapperEditor& editor);
        void setRow(int newRow, bool isSelected);
        void paint(juce::Graphics& graphics) override;
        void resized() override;

    private:
        MidiMapperEditor& owner;
        juce::TextButton edit { "Edit" };
        int row = -1;
        bool selected = false;
    };

    void timerCallback() override;
    int getNumRows() override;
    void paintListBoxItem(int row, juce::Graphics& graphics, int width, int height, bool selected) override;
    juce::Component* refreshComponentForRow(int row, bool selected, juce::Component* existing) override;
    void selectedRowsChanged(int row) override;
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override;
    void refreshMappings();
    void startEditing(int index);
    void finishEditing(bool save);
    void deleteSelected();
    void moveSelected(int direction);
    void updateControls();
    void updateOutputKeyboard();

    MidiMapperProcessor& processor;
    juce::DrawableButton learnButton { "Learn", juce::DrawableButton::ImageFitted };
    juce::DrawableButton clearButton { "Clear", juce::DrawableButton::ImageFitted };
    juce::MidiKeyboardState keyboardState;
    SelectionKeyboard keyboard { keyboardState };
    juce::DrawableButton outputLearnButton { "Learn output", juce::DrawableButton::ImageFitted };
    juce::DrawableButton outputClearButton { "Clear output", juce::DrawableButton::ImageFitted };
    juce::MidiKeyboardState outputKeyboardState;
    SelectionKeyboard outputKeyboard { outputKeyboardState };
    juce::ListBox mapList { "Mappings", this };
    juce::TextButton addButton { "Add" };
    juce::TextButton deleteButton { "Delete" };
    juce::TextButton upButton { "Up" };
    juce::TextButton downButton { "Down" };
    juce::TextButton saveButton { "Save" };
    juce::TextButton cancelButton { "Cancel" };
    juce::Label titleLabel { {}, "Title" };
    juce::TextEditor titleEditor;
    juce::Label inputChannelLabel { {}, "Input channel" };
    juce::ComboBox inputChannel;
    juce::ToggleButton ignoreOctave { "Ignore octave" };
    juce::Label outputChannelLabel { {}, "Output channel" };
    juce::ComboBox outputChannel;
    juce::Label statusLabel;
    juce::TooltipWindow tooltipWindow { this };
    std::vector<NoteMapping> mappings;
    std::uint64_t displayedRevision = 0;
    std::uint64_t editingRevision = 0;
    std::uint64_t lastMatchSequence = 0;
    int editingIndex = -1;
    bool editing = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MidiMapperEditor)
};
