#include "PluginEditor.h"
#include <BinaryData.h>

namespace
{
void configureIconButton(juce::DrawableButton& button, const void* data, std::size_t dataSize)
{
    const auto image = juce::Drawable::createFromImageData(data, dataSize);
    if (image != nullptr)
        button.setImages(image.get());
    else
        juce::Logger::writeToLog("Failed to load icon for " + button.getButtonText());

    button.setColour(juce::DrawableButton::backgroundColourId, juce::Colour(0xff343b48));
    button.setColour(juce::DrawableButton::backgroundOnColourId, juce::Colour(0xff246a94));
    button.setEdgeIndent(8);
}
}

MidiMapperEditor::MidiMapperEditor(MidiMapperProcessor &p)
    : AudioProcessorEditor(&p), processor(p)
{
    configureIconButton(learnButton, BinaryData::Learn_svg, BinaryData::Learn_svgSize);
    learnButton.setTooltip("Learn incoming notes");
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
    clearButton.setTooltip("Clear selected notes");
    clearButton.onClick = [this]
    {
        processor.clearLearnedNotes();
        timerCallback();
    };
    addAndMakeVisible(clearButton);

    addAndMakeVisible(keyboard);
    keyboard.setName("Input keyboard");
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
    keyboard.setKeyWidth(15.0f);
    keyboard.setLowestVisibleKey(48);

    configureIconButton(outputLearnButton, BinaryData::Learn_svg, BinaryData::Learn_svgSize);
    outputLearnButton.setTooltip("Learn output notes");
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
    outputClearButton.setTooltip("Clear output notes");
    outputClearButton.onClick = [this]
    {
        processor.clearOutputNotes();
        timerCallback();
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
    outputKeyboard.setAvailableRange(0, 127);
    outputKeyboard.setKeyWidth(15.0f);
    outputKeyboard.setLowestVisibleKey(48);
    addAndMakeVisible(outputKeyboard);

    addAndMakeVisible(mapList);
    mapList.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xff343b48));
    mapList.setRowHeight(28);
    for (auto* button : { &addButton, &deleteButton, &upButton, &downButton,
                          &saveButton, &cancelButton })
        addAndMakeVisible(button);
    addButton.onClick = [this] { startEditing(-1); };
    deleteButton.onClick = [this] { deleteSelected(); };
    upButton.onClick = [this] { moveSelected(-1); };
    downButton.onClick = [this] { moveSelected(1); };
    saveButton.onClick = [this] { finishEditing(true); };
    cancelButton.onClick = [this] { finishEditing(false); };
    for (auto* component : std::initializer_list<juce::Component*> {
             &titleLabel, &titleEditor, &inputChannelLabel, &inputChannel, &ignoreOctave,
             &outputChannelLabel, &outputChannel })
        addAndMakeVisible(component);
    addAndMakeVisible(statusLabel);
    for (auto* label : { &titleLabel, &inputChannelLabel, &outputChannelLabel })
        label->setColour(juce::Label::textColourId, juce::Colours::white);
    titleEditor.setName("Title");
    inputChannel.setName("Input channel");
    outputChannel.setName("Output channel");
    statusLabel.setColour(juce::Label::textColourId, juce::Colours::orange);
    titleEditor.setTextToShowWhenEmpty("Optional title", juce::Colours::grey);
    inputChannel.addItem("Any", 1);
    outputChannel.addItem("Same as input", 1);
    for (int channel = 1; channel <= 16; ++channel)
    {
        inputChannel.addItem(juce::String(channel), channel + 1);
        outputChannel.addItem(juce::String(channel), channel + 1);
    }

    setResizable(true, true);
    setResizeLimits(820, 420, 1470, 420);
    setSize(1100, 460);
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
    processor.setLearnEnabled(false);
    processor.setOutputLearnEnabled(false);
    if (editing)
    {
        processor.clearLearnedNotes();
        processor.clearOutputNotes();
        processor.setEditing(false);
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
    g.fillAll(juce::Colour(0xff20242c));
    g.setColour(juce::Colours::white);
    g.setFont(22.0f);
    const auto contentWidth = getWidth() - 330;
    g.drawText("MIDI Input", 20, 15, contentWidth - 20, 30, juce::Justification::centredLeft);
    g.setColour(juce::Colour(0xffb6c1ce));
    g.setFont(14.0f);
    g.drawText("Incoming notes (all MIDI channels)", 20, 45, contentWidth - 20, 22,
               juce::Justification::centredLeft);
    g.setColour(juce::Colours::white);
    g.setFont(22.0f);
    g.drawText("Output chord", 20, 165, contentWidth - 20, 30, juce::Justification::centredLeft);
    g.setFont(18.0f);
    g.drawText("Mappings", getWidth() - 290, 15, 270, 25, juce::Justification::centredLeft);
    g.setColour(juce::Colour(0xffb6c1ce));
    g.setFont(10.0f);
    g.drawText("v" MIDI_MAPPER_VERSION_STRING, getWidth() - 92, getHeight() - 19, 70, 14,
               juce::Justification::centredRight);
}

void MidiMapperEditor::resized()
{
    const int contentRight = getWidth() - 320;
    learnButton.setBounds(contentRight - 88, 15, 40, 40);
    clearButton.setBounds(contentRight - 40, 15, 40, 40);
    keyboard.setBounds(20, 80, contentRight - 20, 80);
    outputLearnButton.setBounds(contentRight - 88, 165, 40, 40);
    outputClearButton.setBounds(contentRight - 40, 165, 40, 40);
    outputKeyboard.setBounds(20, 215, contentRight - 20, 80);

    titleLabel.setBounds(20, 300, 120, 24);
    titleEditor.setBounds(140, 300, 230, 24);
    inputChannelLabel.setBounds(20, 328, 120, 24);
    inputChannel.setBounds(140, 328, 150, 24);
    ignoreOctave.setBounds(300, 328, 150, 24);
    outputChannelLabel.setBounds(20, 356, 120, 24);
    outputChannel.setBounds(140, 356, 150, 24);
    statusLabel.setBounds(20, 388, contentRight - 20, 28);

    const int listX = getWidth() - 290;
    addButton.setBounds(listX, 45, 55, 26);
    deleteButton.setBounds(listX + 59, 45, 65, 26);
    upButton.setBounds(listX + 128, 45, 65, 26);
    downButton.setBounds(listX + 197, 45, 73, 26);
    mapList.setBounds(listX, 78, 270, getHeight() - 136);
    saveButton.setBounds(listX, getHeight() - 50, 80, 28);
    cancelButton.setBounds(listX + 90, getHeight() - 50, 80, 28);
}

int MidiMapperEditor::getNumRows()
{
    return static_cast<int>(mappings.size());
}

void MidiMapperEditor::paintListBoxItem(int row, juce::Graphics& graphics, int width, int height, bool selected)
{
    if (row < 0 || row >= static_cast<int>(mappings.size()))
        return;
    if (selected)
        graphics.fillAll(juce::Colour(0xff246a94));
    const auto& mapping = mappings[static_cast<std::size_t>(row)];
    auto label = mapping.title.trim();
    if (label.isEmpty())
    {
        const auto first = std::find(mapping.inputNotes.begin(), mapping.inputNotes.end(), true);
        label = first == mapping.inputNotes.end()
            ? "(No input)"
            : juce::MidiMessage::getMidiNoteName(static_cast<int>(first - mapping.inputNotes.begin()), true, true, 4);
    }
    const auto channel = mapping.inputChannel == 0 ? juce::String("Any") : juce::String(mapping.inputChannel);
    graphics.setColour(juce::Colours::white);
    graphics.setFont(14.0f);
    graphics.drawText(channel + "  " + label, 8, 0, width - 70, height, juce::Justification::centredLeft, true);
}

MidiMapperEditor::MappingRow::MappingRow(MidiMapperEditor& editor) : owner(editor)
{
    setInterceptsMouseClicks(false, true);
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
    edit.setVisible(isSelected);
    repaint();
}

void MidiMapperEditor::MappingRow::paint(juce::Graphics& graphics)
{
    owner.paintListBoxItem(row, graphics, getWidth(), getHeight(), selected);
}

void MidiMapperEditor::MappingRow::resized()
{
    edit.setBounds(getWidth() - 55, 2, 52, getHeight() - 4);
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

void MidiMapperEditor::selectedRowsChanged(int)
{
    updateControls();
}

void MidiMapperEditor::listBoxItemDoubleClicked(int row, const juce::MouseEvent&)
{
    if (! editing)
        startEditing(row);
}

void MidiMapperEditor::refreshMappings()
{
    mappings = processor.getMappings(&displayedRevision);
    mapList.updateContent();
    mapList.repaint();
    updateControls();
    updateOutputKeyboard();
}

void MidiMapperEditor::startEditing(int index)
{
    if (editing || index < -1 || index >= static_cast<int>(mappings.size()))
        return;
    if (! processor.beginEditing(displayedRevision, editingRevision))
    {
        refreshMappings();
        statusLabel.setText("Mappings changed; select a row again.", juce::dontSendNotification);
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
    statusLabel.setText({}, juce::dontSendNotification);
    editingIndex = index;
    editing = true;
    displayedRevision = editingRevision;
    updateControls();
    timerCallback();
    repaint();
}

void MidiMapperEditor::finishEditing(bool save)
{
    if (! editing)
        return;
    int savedRow = -1;
    if (save && processor.getMappingsRevision() != editingRevision)
    {
        statusLabel.setText("Mappings changed; draft discarded.", juce::dontSendNotification);
        save = false;
    }
    if (save)
    {
        NoteMapping draft;
        draft.title = titleEditor.getText().trim();
        draft.inputChannel = inputChannel.getSelectedId() - 1;
        draft.ignoreInputOctave = ignoreOctave.getToggleState();
        draft.outputChannel = outputChannel.getSelectedId() - 1;
        draft.inputNotes = processor.getSelectedNotes(false);
        draft.outputNotes = processor.getSelectedNotes(true);
        auto updated = mappings;
        if (editingIndex < 0)
            updated.push_back(std::move(draft));
        else if (editingIndex < static_cast<int>(updated.size()))
            updated[static_cast<std::size_t>(editingIndex)] = std::move(draft);
        else
        {
            statusLabel.setText("Mapping no longer exists; draft discarded.", juce::dontSendNotification);
            save = false;
        }
        if (save)
        {
            const auto row = editingIndex < 0 ? static_cast<int>(updated.size()) - 1 : editingIndex;
            if (processor.setMappingsIfRevision(std::move(updated), editingRevision))
                savedRow = row;
            else
                statusLabel.setText("Mappings changed; draft discarded.", juce::dontSendNotification);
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
}

void MidiMapperEditor::deleteSelected()
{
    const int row = mapList.getSelectedRow();
    if (editing || row < 0 || row >= static_cast<int>(mappings.size()))
        return;
    auto updated = mappings;
    updated.erase(updated.begin() + row);
    if (! processor.setMappingsIfRevision(std::move(updated), displayedRevision))
        statusLabel.setText("Mappings changed; select a row again.", juce::dontSendNotification);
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
        statusLabel.setText("Mappings changed; select a row again.", juce::dontSendNotification);
        refreshMappings();
        return;
    }
    refreshMappings();
    mapList.selectRow(destination);
}

void MidiMapperEditor::updateControls()
{
    const int row = mapList.getSelectedRow();
    const bool validSelection = row >= 0 && row < static_cast<int>(mappings.size());
    addButton.setEnabled(! editing);
    deleteButton.setEnabled(! editing && validSelection);
    upButton.setEnabled(! editing && validSelection && row > 0);
    downButton.setEnabled(! editing && validSelection && row + 1 < static_cast<int>(mappings.size()));
    mapList.setEnabled(! editing);
    for (auto* component : std::initializer_list<juce::Component*> {
             &learnButton, &clearButton, &outputLearnButton, &outputClearButton,
             &titleLabel, &titleEditor, &inputChannelLabel, &inputChannel, &ignoreOctave, &outputChannelLabel,
             &outputChannel, &saveButton, &cancelButton })
        component->setVisible(editing);
}

void MidiMapperEditor::timerCallback()
{
    if (processor.getMappingsRevision() != displayedRevision)
    {
        if (editing && processor.getMappingsRevision() != editingRevision)
        {
            finishEditing(false);
            statusLabel.setText("Mappings changed; draft discarded.", juce::dontSendNotification);
        }
        else
            refreshMappings();
    }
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
