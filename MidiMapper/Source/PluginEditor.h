#pragma once

#include "PluginProcessor.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <functional>

class MidiMapperEditor final : public juce::AudioProcessorEditor,
                               private juce::Timer,
                               private juce::ListBoxModel,
                               private juce::ChangeListener
{
public:
    explicit MidiMapperEditor(MidiMapperProcessor&);
    ~MidiMapperEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    enum class StatusKind { none, info, error };

    class SelectionKeyboard : public juce::MidiKeyboardComponent
    {
    public:
        explicit SelectionKeyboard(juce::MidiKeyboardState& state)
            : MidiKeyboardComponent(state, juce::MidiKeyboardComponent::horizontalKeyboard) {}

        std::function<void(int)> onNoteClicked;
        void setPreviewNotes(const std::array<bool, 128>& notes, juce::Colour colour);
        void drawPreviewMarkers(juce::Graphics& graphics) const;
        bool mouseDownOnKey(int note, const juce::MouseEvent& event) override;
        bool mouseDraggedToKey(int note, const juce::MouseEvent& event) override;

    private:
        std::array<bool, 128> previewNotes {};
        juce::Colour previewColour;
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
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;
    int getNumRows() override;
    void paintListBoxItem(int row, juce::Graphics& graphics, int width, int height, bool selected) override;
    juce::Component* refreshComponentForRow(int row, bool selected, juce::Component* existing) override;
    void selectedRowsChanged(int row) override;
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override;
    int getDraftRow() const;
    juce::String getRowLabel(int row) const;
    NoteMapping getDraft() const;
    void updateDraftRow();
    void refreshMappings();
    void startEditing(int index);
    bool finishEditing(bool save);
    void setInfoStatus(const juce::String& message);
    void setErrorStatus(const juce::String& message);
    void clearStatus();
    void deleteSelected();
    void moveSelected(int direction);
    void updateControls();
    void updateMappingPreview();
    void updateOutputKeyboard();

    MidiMapperProcessor& processor;
    juce::ToggleButton latchButton { "Latch" };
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
    juce::String draftLabel;
    std::uint64_t displayedRevision = 0;
    std::uint64_t editingRevision = 0;
    std::uint64_t lastMatchSequence = 0;
    juce::uint32 infoStatusStartedAt = 0;
    int editingIndex = -1;
    StatusKind statusKind = StatusKind::none;
    bool editing = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MidiMapperEditor)
};
