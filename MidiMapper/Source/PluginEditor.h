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

    class ButtonLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        void drawDrawableButton(juce::Graphics&, juce::DrawableButton&, bool highlighted, bool down) override;
        void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&,
                                  bool highlighted, bool down) override;
        void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    };

    class SelectionKeyboard : public juce::MidiKeyboardComponent
    {
    public:
        explicit SelectionKeyboard(juce::MidiKeyboardState& state);

        std::function<void(int)> onNoteClicked;
        void setPreviewNotes(const std::array<bool, 128>& notes, juce::Colour colour);
        void drawPreviewMarkers(juce::Graphics& graphics) const;
        bool mouseDownOnKey(int note, const juce::MouseEvent& event) override;
        bool mouseDraggedToKey(int note, const juce::MouseEvent& event) override;
        void drawUpDownButton(juce::Graphics&, int width, int height, bool mouseOver,
                              bool buttonDown, bool movesOctavesUp) override;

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

    class MappingList : public juce::ListBox
    {
    public:
        explicit MappingList(MidiMapperEditor& editor);
        bool keyPressed(const juce::KeyPress& key) override;

    private:
        MidiMapperEditor& owner;
    };

    void timerCallback() override;
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;
    int getNumRows() override;
    void paintListBoxItem(int row, juce::Graphics& graphics, int width, int height, bool selected) override;
    juce::Component* refreshComponentForRow(int row, bool selected, juce::Component* existing) override;
    void selectedRowsChanged(int row) override;
    void listBoxItemClicked(int row, const juce::MouseEvent&) override;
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
    void auditionSelection(int row);
    void restoreEditorSize();
    void configureButton(juce::Button& button);

    MidiMapperProcessor& processor;
    ButtonLookAndFeel buttonLookAndFeel;
    juce::DrawableButton latchButton { "Latch", juce::DrawableButton::ImageFitted };
    juce::DrawableButton monitorButton { "Monitor", juce::DrawableButton::ImageFitted };
    juce::DrawableButton inputMonitorButton { "Monitor input", juce::DrawableButton::ImageFitted };
    juce::DrawableButton learnButton { "Learn", juce::DrawableButton::ImageFitted };
    juce::DrawableButton clearButton { "Clear", juce::DrawableButton::ImageFitted };
    juce::MidiKeyboardState keyboardState;
    SelectionKeyboard keyboard { keyboardState };
    juce::DrawableButton outputLearnButton { "Learn output", juce::DrawableButton::ImageFitted };
    juce::DrawableButton outputClearButton { "Clear output", juce::DrawableButton::ImageFitted };
    juce::MidiKeyboardState outputKeyboardState;
    SelectionKeyboard outputKeyboard { outputKeyboardState };
    MappingList mapList { *this };
    juce::DrawableButton addButton { "Add", juce::DrawableButton::ImageFitted };
    juce::DrawableButton deleteButton { "Delete", juce::DrawableButton::ImageFitted };
    juce::DrawableButton upButton { "Up", juce::DrawableButton::ImageFitted };
    juce::DrawableButton downButton { "Down", juce::DrawableButton::ImageFitted };
    juce::TextButton saveButton { "Save" };
    juce::TextButton cancelButton { "Cancel" };
    juce::Label titleLabel { {}, "Title" };
    juce::TextEditor titleEditor;
    juce::Label inputChannelLabel { {}, "Input channel" };
    juce::ComboBox inputChannel;
    juce::ToggleButton ignoreOctave { "Ignore octave" };
    juce::Label outputChannelLabel { {}, "Output channel" };
    juce::ComboBox outputChannel;
    juce::Label soundLabel { {}, "Sound" };
    juce::ComboBox soundSelection;
    juce::Label statusLabel;
    juce::TooltipWindow tooltipWindow { this };
    std::vector<NoteMapping> mappings;
    juce::String draftLabel;
    std::uint64_t displayedRevision = 0;
    std::uint64_t editingRevision = 0;
    std::uint64_t lastMatchSequence = 0;
    std::uint64_t lastStateRestoreGeneration = 0;
    juce::uint32 infoStatusStartedAt = 0;
    int editingIndex = -1;
    StatusKind statusKind = StatusKind::none;
    bool editing = false;
    bool restoringEditorSize = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MidiMapperEditor)
};
