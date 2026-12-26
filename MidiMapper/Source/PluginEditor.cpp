#include "PluginEditor.h"
#include "ChordNamer.h"
#include "EditorColours.h"
#include "EditorMessages.h"
#include "EditorSizes.h"
#include <BinaryData.h>

namespace
{
int soundItemId(SoundPreset sound)
{
    switch (sound)
    {
        case SoundPreset::none: return 1;
        case SoundPreset::electricPiano: return 3;
        case SoundPreset::hollowPad: return 4;
        case SoundPreset::piano: return 5;
        case SoundPreset::sweepPad: return 6;
        case SoundPreset::churchOrgan: return 7;
        case SoundPreset::rockOrgan: return 8;
        case SoundPreset::string: return 10;
        case SoundPreset::brass: return 9;
    }
    jassertfalse;
    return 1;
}

void configureIconButton(juce::DrawableButton& button, const void* data, std::size_t dataSize)
{
    const auto image = juce::Drawable::createFromImageData(data, dataSize);
    if (image != nullptr)
        button.setImages(image.get());
    else
        juce::Logger::writeToLog("Failed to load icon for " + button.getButtonText());

    button.setColour(juce::DrawableButton::backgroundColourId, EditorColours::controlBackground);
    button.setColour(juce::DrawableButton::backgroundOnColourId, EditorColours::selection);
    button.setEdgeIndent(EditorSizes::iconEdgeIndent);
}
}

void MidiMapperEditor::ButtonLookAndFeel::drawDrawableButton(juce::Graphics& graphics, juce::DrawableButton& button,
                                                              bool highlighted, bool down)
{
    juce::LookAndFeel_V4::drawDrawableButton(graphics, button, highlighted, down);
    if (button.isEnabled() && highlighted)
        graphics.fillAll(EditorColours::buttonHover);
}

void MidiMapperEditor::ButtonLookAndFeel::drawButtonBackground(juce::Graphics& graphics, juce::Button& button,
                                                                const juce::Colour& colour, bool highlighted, bool down)
{
    juce::LookAndFeel_V4::drawButtonBackground(graphics, button,
        button.isEnabled() && highlighted ? colour.overlaidWith(EditorColours::buttonHover) : colour,
        highlighted, down);
}

void MidiMapperEditor::ButtonLookAndFeel::drawToggleButton(juce::Graphics& graphics, juce::ToggleButton& button,
                                                            bool highlighted, bool down)
{
    if (button.isEnabled() && highlighted)
        graphics.fillAll(EditorColours::buttonHover);
    juce::LookAndFeel_V4::drawToggleButton(graphics, button, highlighted, down);
}

void MidiMapperEditor::configureButton(juce::Button& button)
{
    button.setLookAndFeel(&buttonLookAndFeel);
    button.setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

MidiMapperEditor::MidiMapperEditor(MidiMapperProcessor &p)
    : AudioProcessorEditor(&p), processor(p)
{
    configureIconButton(latchButton, BinaryData::Latch_svg, BinaryData::Latch_svgSize);
    configureButton(latchButton);
    addAndMakeVisible(latchButton);
    latchButton.setTooltip(EditorMessages::latchTooltip);
    latchButton.setClickingTogglesState(true);
    latchButton.setToggleState(processor.isLatchEnabled(), juce::dontSendNotification);
    latchButton.onClick = [this]
    {
        processor.setLatchEnabled(latchButton.getToggleState());
        refreshMappings();
        setInfoStatus(latchButton.getToggleState() ? EditorMessages::latchEnabled : EditorMessages::latchDisabled);
    };
    configureIconButton(monitorButton, BinaryData::Monitor_svg, BinaryData::Monitor_svgSize);
    configureButton(monitorButton);
    addAndMakeVisible(monitorButton);
    monitorButton.setTooltip(EditorMessages::monitorTooltip);
    monitorButton.setClickingTogglesState(true);
    monitorButton.setToggleState(processor.isMonitorEnabled(), juce::dontSendNotification);
    monitorButton.onClick = [this]
    {
        processor.setMonitorEnabled(monitorButton.getToggleState());
        refreshMappings();
        setInfoStatus(monitorButton.getToggleState() ? EditorMessages::monitorEnabled : EditorMessages::monitorDisabled);
    };
    configureIconButton(inputMonitorButton, BinaryData::Monitor_svg, BinaryData::Monitor_svgSize);
    configureButton(inputMonitorButton);
    addAndMakeVisible(inputMonitorButton);
    inputMonitorButton.setTooltip(EditorMessages::inputMonitorTooltip);
    inputMonitorButton.setClickingTogglesState(true);
    inputMonitorButton.setToggleState(processor.isInputMonitorEnabled(), juce::dontSendNotification);
    inputMonitorButton.onClick = [this]
    {
        processor.setInputMonitorEnabled(inputMonitorButton.getToggleState());
        refreshMappings();
        setInfoStatus(inputMonitorButton.getToggleState() ? EditorMessages::inputMonitorEnabled
                                                          : EditorMessages::inputMonitorDisabled);
    };
    configureIconButton(learnButton, BinaryData::Learn_svg, BinaryData::Learn_svgSize);
    configureButton(learnButton);
    learnButton.setTooltip(EditorMessages::inputLearnTooltip);
    learnButton.setClickingTogglesState(true);
    learnButton.setToggleState(processor.isLearnEnabled(), juce::dontSendNotification);
    learnButton.onClick = [this]
    {
        if (learnButton.getToggleState())
        {
            outputLearnButton.setToggleState(false, juce::dontSendNotification);
            processor.setOutputLearnEnabled(false);
        }
        processor.setLearnEnabled(learnButton.getToggleState());
    };
    addAndMakeVisible(learnButton);

    configureIconButton(clearButton, BinaryData::Clear_svg, BinaryData::Clear_svgSize);
    configureButton(clearButton);
    clearButton.setTooltip(EditorMessages::inputClearTooltip);
    clearButton.onClick = [this]
    {
        processor.clearLearnedNotes();
        timerCallback();
        setInfoStatus(EditorMessages::inputCleared);
    };
    addAndMakeVisible(clearButton);

    addAndMakeVisible(keyboard);
    keyboard.setName("Input keyboard");
    keyboard.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, EditorColours::inputKeyDown);
    keyboard.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, EditorColours::inputKeyHover);
    keyboard.onNoteClicked = [this](int note)
    {
        if (editing)
        {
            processor.toggleLearnedNote(note);
            timerCallback();
        }
    };
    keyboard.setWantsKeyboardFocus(false);
    keyboard.setAvailableRange(0, 127);
    keyboard.setKeyWidth(EditorSizes::keyWidth);
    keyboard.setLowestVisibleKey(48);

    configureIconButton(outputLearnButton, BinaryData::Learn_svg, BinaryData::Learn_svgSize);
    configureButton(outputLearnButton);
    outputLearnButton.setTooltip(EditorMessages::outputLearnTooltip);
    outputLearnButton.setClickingTogglesState(true);
    outputLearnButton.onClick = [this]
    {
        if (outputLearnButton.getToggleState())
        {
            learnButton.setToggleState(false, juce::dontSendNotification);
            processor.setLearnEnabled(false);
        }
        processor.setOutputLearnEnabled(outputLearnButton.getToggleState());
    };
    addAndMakeVisible(outputLearnButton);
    configureIconButton(outputClearButton, BinaryData::Clear_svg, BinaryData::Clear_svgSize);
    configureButton(outputClearButton);
    outputClearButton.setTooltip(EditorMessages::outputClearTooltip);
    outputClearButton.onClick = [this]
    {
        processor.clearOutputNotes();
        timerCallback();
        setInfoStatus(EditorMessages::outputCleared);
    };
    addAndMakeVisible(outputClearButton);
    outputKeyboard.onNoteClicked = [this](int note)
    {
        if (editing)
        {
            processor.toggleOutputNote(note);
            timerCallback();
        }
    };
    outputKeyboard.setWantsKeyboardFocus(false);
    outputKeyboard.setName("Output keyboard");
    outputKeyboard.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, EditorColours::outputKeyDown);
    outputKeyboard.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, EditorColours::outputKeyHover);
    outputKeyboard.setAvailableRange(0, 127);
    outputKeyboard.setKeyWidth(EditorSizes::keyWidth);
    outputKeyboard.setLowestVisibleKey(48);
    addAndMakeVisible(outputKeyboard);

    addAndMakeVisible(mapList);
    mapList.setColour(juce::ListBox::backgroundColourId, EditorColours::controlBackground);
    mapList.setRowHeight(EditorSizes::mappingRowHeight);
    configureIconButton(addButton, BinaryData::Add_svg, BinaryData::Add_svgSize);
    configureIconButton(deleteButton, BinaryData::Delete_svg, BinaryData::Delete_svgSize);
    configureIconButton(upButton, BinaryData::Up_svg, BinaryData::Up_svgSize);
    configureIconButton(downButton, BinaryData::Down_svg, BinaryData::Down_svgSize);
    addButton.setTooltip(EditorMessages::addTooltip);
    deleteButton.setTooltip(EditorMessages::deleteTooltip);
    upButton.setTooltip(EditorMessages::upTooltip);
    downButton.setTooltip(EditorMessages::downTooltip);
    for (auto* button : std::initializer_list<juce::Button*> { &addButton, &deleteButton, &upButton, &downButton,
                                                                &saveButton, &cancelButton })
    {
        configureButton(*button);
        addAndMakeVisible(button);
    }
    addButton.onClick = [this] { startEditing(-1); };
    deleteButton.onClick = [this] { deleteSelected(); };
    upButton.onClick = [this] { moveSelected(-1); };
    downButton.onClick = [this] { moveSelected(1); };
    saveButton.onClick = [this]
    {
        if (finishEditing(true))
            setInfoStatus(EditorMessages::mappingSaved);
    };
    cancelButton.onClick = [this]
    {
        if (editing)
        {
            finishEditing(false);
            setInfoStatus(EditorMessages::editCancelled);
        }
    };
    for (auto* component : std::initializer_list<juce::Component*> {
             &titleLabel, &titleEditor, &inputChannelLabel, &inputChannel, &ignoreOctave,
             &outputChannelLabel, &outputChannel, &soundLabel, &soundSelection })
        addAndMakeVisible(component);
    addAndMakeVisible(statusLabel);
    for (auto* label : { &titleLabel, &inputChannelLabel, &outputChannelLabel, &soundLabel })
        label->setColour(juce::Label::textColourId, EditorColours::text);
    titleEditor.setName("Title");
    inputChannel.setName("Input channel");
    outputChannel.setName("Output channel");
    soundSelection.setName("Sound");
    soundSelection.setTooltip(EditorMessages::soundTooltip);
    soundSelection.setScrollWheelEnabled(true);
    soundSelection.addItem("None", 1);
    soundSelection.addItem("Brass", 9);
    soundSelection.addItem("Church Organ", 7);
    soundSelection.addItem("Electric Piano", 3);
    soundSelection.addItem("Hollow Pad", 4);
    soundSelection.addItem("Piano", 5);
    soundSelection.addItem("Rock Organ", 8);
    soundSelection.addItem("String", 10);
    soundSelection.addItem("Sweep Pad", 6);
    soundSelection.setSelectedId(soundItemId(processor.getSound()), juce::dontSendNotification);
    soundSelection.onChange = [this]
    {
        if (processor.getStateRestoreGeneration() != lastStateRestoreGeneration)
        {
            soundSelection.setSelectedId(soundItemId(processor.getSound()), juce::dontSendNotification);
            return;
        }
        switch (soundSelection.getSelectedId())
        {
            case 1: processor.setSound(SoundPreset::none); break;
            case 3: processor.setSound(SoundPreset::electricPiano); break;
            case 4: processor.setSound(SoundPreset::hollowPad); break;
            case 5: processor.setSound(SoundPreset::piano); break;
            case 6: processor.setSound(SoundPreset::sweepPad); break;
            case 7: processor.setSound(SoundPreset::churchOrgan); break;
            case 8: processor.setSound(SoundPreset::rockOrgan); break;
            case 9: processor.setSound(SoundPreset::brass); break;
            case 10: processor.setSound(SoundPreset::string); break;
            default: jassertfalse; break;
        }
    };
    statusLabel.setName("Status");
    statusLabel.setFont(statusLabel.getFont().withHeight(EditorSizes::statusFont));
    statusLabel.setColour(juce::Label::textColourId, EditorColours::statusText);
    titleEditor.setTextToShowWhenEmpty("Optional title", EditorColours::placeholderText);
    titleEditor.onTextChange = [this] { updateDraftRow(); };
    ignoreOctave.onClick = [this] { updateDraftRow(); };
    configureButton(ignoreOctave);
    inputChannel.addItem("Any", 1);
    outputChannel.addItem("Same as input", 1);
    for (int channel = 1; channel <= 16; ++channel)
    {
        inputChannel.addItem(juce::String(channel), channel + 1);
        outputChannel.addItem(juce::String(channel), channel + 1);
    }

    lastStateRestoreGeneration = processor.getStateRestoreGeneration();
    setResizable(true, true);
    setResizeLimits(EditorSizes::minWidth, EditorSizes::minHeight, EditorSizes::maxWidth, EditorSizes::maxHeight);
    restoreEditorSize();
    keyboard.addChangeListener(this);
    outputKeyboard.addChangeListener(this);
    refreshMappings();
    if (! mappings.empty())
        mapList.selectRow(0);
    std::uint64_t matchRevision = 0;
    int matchRow = -1;
    processor.getLastMappingMatch(lastMatchSequence, matchRevision, matchRow);
    updateControls();
    startTimerHz(30);
}

MidiMapperEditor::~MidiMapperEditor()
{
    keyboard.removeChangeListener(this);
    outputKeyboard.removeChangeListener(this);
    processor.setLearnEnabled(false);
    processor.setOutputLearnEnabled(false);
    if (editing)
    {
        processor.clearLearnedNotes();
        processor.clearOutputNotes();
        processor.setEditing(false);
    }
}

MidiMapperEditor::SelectionKeyboard::SelectionKeyboard(juce::MidiKeyboardState& state)
    : MidiKeyboardComponent(state, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    for (auto* child : getChildren())
        if (auto* button = dynamic_cast<juce::Button*>(child))
            button->setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void MidiMapperEditor::SelectionKeyboard::drawUpDownButton(juce::Graphics& graphics, int width, int height,
                                                           bool mouseOver, bool buttonDown, bool movesOctavesUp)
{
    MidiKeyboardComponent::drawUpDownButton(graphics, width, height, mouseOver, buttonDown, movesOctavesUp);
    if (mouseOver)
        graphics.fillAll(EditorColours::buttonHover);
}

void MidiMapperEditor::changeListenerCallback(juce::ChangeBroadcaster* source)
{
    if (source == &keyboard)
        outputKeyboard.setLowestVisibleKey(keyboard.getLowestVisibleKey());
    else if (source == &outputKeyboard)
        keyboard.setLowestVisibleKey(outputKeyboard.getLowestVisibleKey());
    repaint();
}

void MidiMapperEditor::SelectionKeyboard::setPreviewNotes(const std::array<bool, 128>& notes, juce::Colour colour)
{
    if (previewNotes != notes || previewColour != colour)
    {
        previewNotes = notes;
        previewColour = colour;
    }
}

void MidiMapperEditor::SelectionKeyboard::drawPreviewMarkers(juce::Graphics& graphics) const
{
    constexpr auto diameter = EditorSizes::previewDiameter;
    graphics.setColour(previewColour);
    for (int note = getRangeStart(); note <= getRangeEnd(); ++note)
    {
        if (! previewNotes[static_cast<std::size_t>(note)])
            continue;
        const auto x = getRectangleForKey(note).getCentreX();
        if (x < diameter * 0.5f || x > static_cast<float>(getWidth()) - diameter * 0.5f)
            continue;
        bool covered = false;
        for (auto* child : getChildren())
            if (child->isVisible() && x >= static_cast<float>(child->getX())
                && x < static_cast<float>(child->getRight()))
                covered = true;
        if (! covered)
            graphics.fillEllipse(static_cast<float>(getX()) + x - diameter * 0.5f,
                                 static_cast<float>(getY()) - EditorSizes::previewTopOffset, diameter, diameter);
    }
}

bool MidiMapperEditor::SelectionKeyboard::mouseDownOnKey(int note, const juce::MouseEvent& event)
{
    if (event.mods.isLeftButtonDown() && onNoteClicked)
        onNoteClicked(note);
    return false;
}

bool MidiMapperEditor::SelectionKeyboard::mouseDraggedToKey(int, const juce::MouseEvent&)
{
    return false;
}

void MidiMapperEditor::paint(juce::Graphics &g)
{
    g.fillAll(EditorColours::background);
    g.setColour(EditorColours::text);
    g.setFont(EditorSizes::headingFont);
    const auto contentWidth = getWidth() - EditorSizes::headingRightInset;
    g.drawText("MIDI Input",
               EditorSizes::inputHeading.withWidth(contentWidth - EditorSizes::inputHeading.getX()),
               juce::Justification::centredLeft);
    g.setColour(EditorColours::secondaryText);
    g.setFont(EditorSizes::subtitleFont);
    g.drawText("Incoming notes (all MIDI channels)",
               EditorSizes::inputSubtitle.withWidth(contentWidth - EditorSizes::inputSubtitle.getX()),
               juce::Justification::centredLeft);
    g.setColour(EditorColours::text);
    g.setFont(EditorSizes::headingFont);
    g.drawText("Output chord",
               EditorSizes::outputHeading.withWidth(contentWidth - EditorSizes::outputHeading.getX()),
               juce::Justification::centredLeft);
    g.setFont(EditorSizes::mappingHeadingFont);
    g.drawText("Mappings", EditorSizes::mappingHeading.translated(getWidth() - EditorSizes::mappingPanelRightInset, 0),
               juce::Justification::centredLeft);
    g.setColour(EditorColours::statusBackground);
    g.fillRect(0, getHeight() - EditorSizes::statusHeight, getWidth(), EditorSizes::statusHeight);
    g.setColour(EditorColours::secondaryText);
    g.setFont(EditorSizes::versionFont);
    g.drawText("v" MIDI_MAPPER_VERSION_STRING,
               EditorSizes::versionLabel.translated(getWidth() - EditorSizes::versionRightInset,
                                                    getHeight() - EditorSizes::versionBottomInset),
               juce::Justification::centredRight);
    keyboard.drawPreviewMarkers(g);
    outputKeyboard.drawPreviewMarkers(g);
    if (editing)
    {
        g.setColour(EditorColours::editModeBorder);
        g.drawRect(getLocalBounds(), EditorSizes::editModeBorderThickness);
    }
}

void MidiMapperEditor::resized()
{
    if (! restoringEditorSize)
        processor.setEditorSize(getWidth(), getHeight());
    const int contentRight = getWidth() - EditorSizes::contentRightInset;
    inputMonitorButton.setBounds(EditorSizes::inputMonitorButton);
    latchButton.setBounds(EditorSizes::latchButton.translated(contentRight, 0));
    learnButton.setBounds(EditorSizes::inputLearnButton.translated(contentRight, 0));
    clearButton.setBounds(EditorSizes::inputClearButton.translated(contentRight, 0));
    keyboard.setBounds(EditorSizes::inputKeyboard.withWidth(contentRight - EditorSizes::inputKeyboard.getX()));
    outputLearnButton.setBounds(EditorSizes::outputLearnButton.translated(contentRight, 0));
    outputClearButton.setBounds(EditorSizes::outputClearButton.translated(contentRight, 0));
    outputKeyboard.setBounds(EditorSizes::outputKeyboard.withWidth(contentRight - EditorSizes::outputKeyboard.getX()));

    titleLabel.setBounds(EditorSizes::titleLabel);
    titleEditor.setBounds(EditorSizes::titleEditor);
    inputChannelLabel.setBounds(EditorSizes::inputChannelLabel);
    inputChannel.setBounds(EditorSizes::inputChannel);
    ignoreOctave.setBounds(EditorSizes::ignoreOctave);
    outputChannelLabel.setBounds(EditorSizes::outputChannelLabel);
    outputChannel.setBounds(EditorSizes::outputChannel);
    soundLabel.setBounds(EditorSizes::soundLabel);
    soundSelection.setBounds(EditorSizes::soundSelection);
    statusLabel.setBounds(EditorSizes::statusLeftInset, getHeight() - EditorSizes::statusHeight,
                          getWidth() - EditorSizes::statusWidthInset, EditorSizes::statusHeight);

    const int listX = getWidth() - EditorSizes::mappingPanelRightInset;
    addButton.setBounds(EditorSizes::addButton.translated(listX, 0));
    deleteButton.setBounds(EditorSizes::deleteButton.translated(listX, 0));
    upButton.setBounds(EditorSizes::upButton.translated(listX, 0));
    downButton.setBounds(EditorSizes::downButton.translated(listX, 0));
    monitorButton.setBounds(EditorSizes::monitorButton.translated(listX, 0));
    mapList.setBounds(EditorSizes::mappingList.withHeight(getHeight() - EditorSizes::mappingListHeightInset)
                                                 .translated(listX, 0));
    saveButton.setBounds(EditorSizes::saveButton.translated(listX, getHeight() - EditorSizes::mappingButtonsBottomInset));
    cancelButton.setBounds(EditorSizes::cancelButton.translated(listX, getHeight() - EditorSizes::mappingButtonsBottomInset));
}

void MidiMapperEditor::restoreEditorSize()
{
    const auto [width, height] = processor.getEditorSize();
    restoringEditorSize = true;
    setBoundsConstrained(getBounds().withSize(width > 0 ? width : EditorSizes::initialWidth,
                                              height > 0 ? height : EditorSizes::initialHeight));
    if (lastStateRestoreGeneration == processor.getStateRestoreGeneration())
        processor.setEditorSize(getWidth(), getHeight());
    restoringEditorSize = false;
}

int MidiMapperEditor::getNumRows()
{
    return static_cast<int>(mappings.size()) + (editing && editingIndex < 0 ? 1 : 0);
}

void MidiMapperEditor::paintListBoxItem(int row, juce::Graphics& graphics, int width, int height, bool selected)
{
    if (row < 0 || row >= getNumRows())
        return;
    if (selected)
        graphics.fillAll(EditorColours::selection);
    graphics.setColour(EditorColours::text);
    graphics.setFont(EditorSizes::mappingRowFont);
    graphics.drawText(getRowLabel(row), EditorSizes::mappingTextLeftInset, 0,
                      width - EditorSizes::mappingTextRightInset, height,
                      juce::Justification::centredLeft, true);
}

MidiMapperEditor::MappingList::MappingList(MidiMapperEditor& editor)
    : juce::ListBox("Mappings", &editor), owner(editor)
{
}

bool MidiMapperEditor::MappingList::keyPressed(const juce::KeyPress& key)
{
    const auto previousRow = getSelectedRow();
    const auto handled = juce::ListBox::keyPressed(key);
    if (getSelectedRow() != previousRow)
        owner.auditionSelection(getSelectedRow());
    return handled;
}

MidiMapperEditor::MappingRow::MappingRow(MidiMapperEditor& editor) : owner(editor)
{
    setInterceptsMouseClicks(false, true);
    owner.configureButton(edit);
    addAndMakeVisible(edit);
    edit.onClick = [this]
    {
        owner.mapList.selectRow(row);
        owner.startEditing(row);
    };
}

void MidiMapperEditor::MappingRow::setRow(int newRow, bool isSelected)
{
    row = newRow;
    selected = isSelected;
    setName(owner.getRowLabel(row));
    edit.setVisible(isSelected && ! owner.editing);
    repaint();
}

void MidiMapperEditor::MappingRow::paint(juce::Graphics& graphics)
{
    owner.paintListBoxItem(row, graphics, getWidth(), getHeight(), selected);
}

void MidiMapperEditor::MappingRow::resized()
{
    edit.setBounds(getWidth() - EditorSizes::rowEditRightInset, EditorSizes::rowEditVerticalInset,
                   EditorSizes::rowEditWidth, getHeight() - 2 * EditorSizes::rowEditVerticalInset);
}

juce::Component* MidiMapperEditor::refreshComponentForRow(int row, bool selected, juce::Component* existing)
{
    auto* component = dynamic_cast<MappingRow*>(existing);
    if (component == nullptr)
    {
        delete existing;
        component = new MappingRow(*this);
    }
    component->setRow(row, selected);
    return component;
}

void MidiMapperEditor::selectedRowsChanged(int row)
{
    if (editing && row != getDraftRow())
    {
        mapList.selectRow(getDraftRow(), true);
        return;
    }
    updateControls();
    updateMappingPreview();
}

void MidiMapperEditor::listBoxItemClicked(int row, const juce::MouseEvent&)
{
    auditionSelection(row);
}

void MidiMapperEditor::auditionSelection(int row)
{
    if (! editing && processor.isMonitorEnabled() && row >= 0
        && row < static_cast<int>(mappings.size()))
        processor.requestMonitor(row, displayedRevision);
}

void MidiMapperEditor::listBoxItemDoubleClicked(int row, const juce::MouseEvent&)
{
    if (row < 0 || row >= static_cast<int>(mappings.size()) || (editing && row == editingIndex))
        return;
    const bool savedDraft = editing;
    if (editing && ! finishEditing(true))
        return;
    mapList.selectRow(row);
    startEditing(row);
    if (savedDraft && editing)
        setInfoStatus(EditorMessages::mappingSaved);
}

int MidiMapperEditor::getDraftRow() const
{
    return editingIndex < 0 ? static_cast<int>(mappings.size()) : editingIndex;
}

juce::String MidiMapperEditor::getRowLabel(int row) const
{
    if (editing && row == getDraftRow())
        return draftLabel;
    if (row >= 0 && row < static_cast<int>(mappings.size()))
        return ChordNamer::mappingLabel(mappings[static_cast<std::size_t>(row)]);
    return {};
}

NoteMapping MidiMapperEditor::getDraft() const
{
    NoteMapping draft;
    draft.title = titleEditor.getText().trim();
    draft.inputChannel = inputChannel.getSelectedId() - 1;
    draft.ignoreInputOctave = ignoreOctave.getToggleState();
    draft.outputChannel = outputChannel.getSelectedId() - 1;
    draft.inputNotes = processor.getSelectedNotes(false);
    draft.outputNotes = processor.getSelectedNotes(true);
    return draft;
}

void MidiMapperEditor::updateDraftRow()
{
    if (! editing)
        return;
    const auto label = ChordNamer::mappingLabel(getDraft());
    if (label == draftLabel)
        return;
    draftLabel = label;
    if (auto* component = dynamic_cast<MappingRow*>(mapList.getComponentForRowNumber(getDraftRow())))
        component->setRow(getDraftRow(), mapList.isRowSelected(getDraftRow()));
    mapList.repaintRow(getDraftRow());
}

void MidiMapperEditor::refreshMappings()
{
    mappings = processor.getMappings(&displayedRevision);
    latchButton.setToggleState(processor.isLatchEnabled(), juce::dontSendNotification);
    monitorButton.setToggleState(processor.isMonitorEnabled(), juce::dontSendNotification);
    inputMonitorButton.setToggleState(processor.isInputMonitorEnabled(), juce::dontSendNotification);
    mapList.updateContent();
    mapList.repaint();
    updateControls();
    updateMappingPreview();
    updateOutputKeyboard();
}

void MidiMapperEditor::startEditing(int index)
{
    if (editing || index < -1 || index >= static_cast<int>(mappings.size()))
        return;
    if (! processor.beginEditing(displayedRevision, editingRevision))
    {
        refreshMappings();
        setErrorStatus(EditorMessages::mappingsChanged);
        return;
    }
    NoteMapping draft;
    if (index >= 0)
        draft = mappings[static_cast<std::size_t>(index)];
    else
        for (int note = 0; note < 128; ++note)
        {
            const auto held = processor.getNoteChannels(note) != 0;
            draft.inputNotes[static_cast<std::size_t>(note)] = held;
            draft.outputNotes[static_cast<std::size_t>(note)] = held;
        }
    processor.setLearnEnabled(false);
    processor.setOutputLearnEnabled(false);
    learnButton.setToggleState(false, juce::dontSendNotification);
    outputLearnButton.setToggleState(false, juce::dontSendNotification);
    processor.setSelectedNotes(false, draft.inputNotes);
    processor.setSelectedNotes(true, draft.outputNotes);
    titleEditor.setText(draft.title, false);
    inputChannel.setSelectedId(draft.inputChannel + 1, juce::dontSendNotification);
    ignoreOctave.setToggleState(draft.ignoreInputOctave, juce::dontSendNotification);
    outputChannel.setSelectedId(draft.outputChannel + 1, juce::dontSendNotification);
    clearStatus();
    editingIndex = index;
    editing = true;
    displayedRevision = editingRevision;
    draftLabel = ChordNamer::mappingLabel(getDraft());
    mapList.updateContent();
    mapList.selectRow(getDraftRow());
    updateControls();
    updateMappingPreview();
    timerCallback();
    repaint();
}

bool MidiMapperEditor::finishEditing(bool save)
{
    if (! editing)
        return false;
    int savedRow = -1;
    if (save && processor.getMappingsRevision() != editingRevision)
    {
        setErrorStatus(EditorMessages::draftDiscarded);
        save = false;
    }
    if (save)
    {
        auto draft = getDraft();
        auto updated = mappings;
        if (editingIndex < 0)
            updated.push_back(std::move(draft));
        else if (editingIndex < static_cast<int>(updated.size()))
            updated[static_cast<std::size_t>(editingIndex)] = std::move(draft);
        else
        {
            setErrorStatus(EditorMessages::mappingMissing);
            save = false;
        }
        if (save)
        {
            const auto row = editingIndex < 0 ? static_cast<int>(updated.size()) - 1 : editingIndex;
            if (processor.setMappingsIfRevision(std::move(updated), editingRevision))
                savedRow = row;
            else
                setErrorStatus(EditorMessages::draftDiscarded);
        }
    }
    processor.setLearnEnabled(false);
    processor.setOutputLearnEnabled(false);
    processor.clearLearnedNotes();
    processor.clearOutputNotes();
    processor.setEditing(false);
    editing = false;
    refreshMappings();
    if (savedRow >= 0)
        mapList.selectRow(savedRow);
    timerCallback();
    repaint();
    return savedRow >= 0;
}

void MidiMapperEditor::setInfoStatus(const juce::String& message)
{
    if (statusKind == StatusKind::error)
        return;
    statusKind = StatusKind::info;
    statusLabel.setColour(juce::Label::textColourId, EditorColours::statusText);
    statusLabel.setText(message, juce::dontSendNotification);
    infoStatusStartedAt = juce::Time::getMillisecondCounter();
}

void MidiMapperEditor::setErrorStatus(const juce::String& message)
{
    statusKind = StatusKind::error;
    statusLabel.setColour(juce::Label::textColourId, EditorColours::statusErrorText);
    statusLabel.setText(message, juce::dontSendNotification);
}

void MidiMapperEditor::clearStatus()
{
    statusKind = StatusKind::none;
    statusLabel.setText({}, juce::dontSendNotification);
}

void MidiMapperEditor::deleteSelected()
{
    const int row = mapList.getSelectedRow();
    if (editing || row < 0 || row >= static_cast<int>(mappings.size()))
        return;
    auto updated = mappings;
    updated.erase(updated.begin() + row);
    if (! processor.setMappingsIfRevision(std::move(updated), displayedRevision))
        setErrorStatus(EditorMessages::mappingsChanged);
    else
        setInfoStatus(EditorMessages::mappingDeleted);
    refreshMappings();
}

void MidiMapperEditor::moveSelected(int direction)
{
    const int row = mapList.getSelectedRow();
    const int destination = row + direction;
    if (editing || row < 0 || destination < 0 || destination >= static_cast<int>(mappings.size()))
        return;
    auto updated = mappings;
    std::swap(updated[static_cast<std::size_t>(row)], updated[static_cast<std::size_t>(destination)]);
    if (! processor.setMappingsIfRevision(std::move(updated), displayedRevision))
    {
        setErrorStatus(EditorMessages::mappingsChanged);
        refreshMappings();
        return;
    }
    refreshMappings();
    mapList.selectRow(destination);
    setInfoStatus(direction < 0 ? EditorMessages::mappingMovedUp : EditorMessages::mappingMovedDown);
}

void MidiMapperEditor::updateControls()
{
    const int row = mapList.getSelectedRow();
    const bool validSelection = row >= 0 && row < static_cast<int>(mappings.size());
    latchButton.setEnabled(! editing);
    monitorButton.setEnabled(! editing);
    inputMonitorButton.setEnabled(! editing);
    addButton.setEnabled(! editing);
    deleteButton.setEnabled(! editing && validSelection);
    upButton.setEnabled(! editing && validSelection && row > 0);
    downButton.setEnabled(! editing && validSelection && row + 1 < static_cast<int>(mappings.size()));
    for (auto* component : std::initializer_list<juce::Component*> {
             &learnButton, &clearButton, &outputLearnButton, &outputClearButton,
             &titleLabel, &titleEditor, &inputChannelLabel, &inputChannel, &ignoreOctave, &outputChannelLabel,
             &outputChannel, &saveButton, &cancelButton })
        component->setVisible(editing);
}

void MidiMapperEditor::updateMappingPreview()
{
    std::array<bool, 128> inputNotes {}, outputNotes {};
    const int row = mapList.getSelectedRow();
    if (! editing && row >= 0 && row < static_cast<int>(mappings.size()))
    {
        const auto& mapping = mappings[static_cast<std::size_t>(row)];
        for (int note = 0; note < 128; ++note)
            inputNotes[static_cast<std::size_t>(note)] = mapping.matchesInputNote(note);
        outputNotes = mapping.outputNotes;
    }
    keyboard.setPreviewNotes(inputNotes, EditorColours::inputKeyPreview);
    outputKeyboard.setPreviewNotes(outputNotes, EditorColours::outputKeyPreview);
    repaint();
}

void MidiMapperEditor::timerCallback()
{
    const auto restoreGeneration = processor.getStateRestoreGeneration();
    if (restoreGeneration != lastStateRestoreGeneration)
    {
        lastStateRestoreGeneration = restoreGeneration;
        soundSelection.setSelectedId(soundItemId(processor.getSound()), juce::dontSendNotification);
        restoreEditorSize();
    }
    if (statusKind == StatusKind::info && juce::Time::getMillisecondCounter() - infoStatusStartedAt >= 3000)
        clearStatus();
    if (processor.getMappingsRevision() != displayedRevision)
    {
        if (editing && processor.getMappingsRevision() != editingRevision)
        {
            finishEditing(false);
            setErrorStatus(EditorMessages::draftDiscarded);
        }
        else
            refreshMappings();
    }
    updateDraftRow();
    std::uint64_t matchSequence = 0, matchRevision = 0;
    int matchRow = -1;
    if (processor.getLastMappingMatch(matchSequence, matchRevision, matchRow)
        && matchSequence != lastMatchSequence)
    {
        lastMatchSequence = matchSequence;
        if (! editing && matchRevision == displayedRevision)
        {
            if (matchRow < 0)
                mapList.deselectAllRows();
            else if (matchRow < static_cast<int>(mappings.size()))
                mapList.selectRow(matchRow);
        }
    }
    for (int note = 0; note < 128; ++note)
    {
        const auto channels = processor.getDisplayedNoteChannels(note);
        for (int channel = 1; channel <= 16; ++channel)
        {
            const auto isDown = (channels & (1u << (channel - 1))) != 0;
            if (isDown != keyboardState.isNoteOn(channel, note))
                keyboardState.processNextMidiEvent(isDown
                                                       ? juce::MidiMessage::noteOn(channel, note, 1.0f)
                                                       : juce::MidiMessage::noteOff(channel, note));
        }
    }
    updateOutputKeyboard();
}

void MidiMapperEditor::updateOutputKeyboard()
{
    std::array<bool, 128> outputNotes {};
    if (editing)
        outputNotes = processor.getSelectedNotes(true);
    else
        for (int note = 0; note < 128; ++note)
            outputNotes[static_cast<std::size_t>(note)] = processor.getOutputNoteChannels(note) != 0;
    for (int note = 0; note < 128; ++note)
    {
        const auto outputDown = outputNotes[static_cast<std::size_t>(note)];
        if (outputDown != outputKeyboardState.isNoteOn(1, note))
            outputKeyboardState.processNextMidiEvent(outputDown
                ? juce::MidiMessage::noteOn(1, note, 1.0f)
                : juce::MidiMessage::noteOff(1, note));
    }
}
