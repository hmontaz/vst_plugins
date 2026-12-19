#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <algorithm>
#include <cstring>
#include <iostream>

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    MidiMapperProcessor processor;
    juce::AudioBuffer<float> audio(0, 128);
    juce::MidiBuffer midi;
    int failures = 0;
    const auto check = [&failures](bool condition, const char* message)
    {
        if (! condition)
        {
            std::cerr << message << '\n';
            ++failures;
        }
    };
    const auto process = [&](const juce::MidiMessage& message)
    {
        midi.clear();
        midi.addEvent(message, 17);
        processor.processBlock(audio, midi);
        const auto event = *midi.begin();
        const auto result = event.getMessage();
        check(midi.getNumEvents() == 1 && event.samplePosition == 17
                  && result.getRawDataSize() == message.getRawDataSize()
                  && std::memcmp(result.getRawData(), message.getRawData(),
                                 static_cast<std::size_t>(message.getRawDataSize())) == 0,
              "MIDI input must pass through unchanged");
    };

    processor.prepareToPlay(44100.0, 128);
    processor.setEditing(true);
    processor.processBlock(audio, midi);
    midi.clear();
    process(juce::MidiMessage::noteOn(1, 60, 0.8f));
    process(juce::MidiMessage::noteOn(2, 60, 0.8f));
    check(processor.getNoteChannels(60) == 3, "Notes should be tracked independently by channel");
    process(juce::MidiMessage::noteOff(1, 60));
    check(processor.getNoteChannels(60) == 2, "Releasing one channel must not clear another");
    process(juce::MidiMessage::noteOn(2, 60, static_cast<juce::uint8>(0)));
    check(processor.getNoteChannels(60) == 0, "A zero-velocity note-on must release the note");
    process(juce::MidiMessage::noteOn(1, 0, 0.8f));
    process(juce::MidiMessage::noteOn(2, 127, 0.8f));
    process(juce::MidiMessage::allNotesOff(1));
    check(processor.getNoteChannels(0) == 0 && processor.getNoteChannels(127) == 2,
          "All notes off must only clear the specified channel");
    process(juce::MidiMessage::allSoundOff(2));
    check(processor.getNoteChannels(127) == 0, "All sound off must clear its channel");
    process(juce::MidiMessage::noteOn(1, 60, 0.8f));
    processor.releaseResources();
    check(processor.getNoteChannels(60) == 0, "Releasing resources must clear the monitor");

    MidiMapperEditor editor(processor);
    juce::MidiKeyboardComponent* keyboard = nullptr;
    juce::Button* learnButton = nullptr;
    juce::Button* clearButton = nullptr;
    juce::Button* addButton = nullptr;
    for (auto* child : editor.getChildren())
    {
        if (auto* candidate = dynamic_cast<juce::MidiKeyboardComponent*>(child))
            if (candidate->getName() == "Input keyboard")
                keyboard = candidate;
        if (auto* candidate = dynamic_cast<juce::Button*>(child))
        {
            if (candidate->getButtonText() == "Learn")
                learnButton = candidate;
            else if (candidate->getButtonText() == "Clear")
                clearButton = candidate;
            else if (candidate->getButtonText() == "Add")
                addButton = candidate;
        }
    }
    check(addButton != nullptr && addButton->onClick, "Editor must contain an Add button");
    if (addButton != nullptr && addButton->onClick)
        addButton->onClick();
    check(keyboard != nullptr, "Editor must contain a keyboard");
    if (keyboard != nullptr)
    {
        const auto initialHeight = keyboard->getHeight();
        const auto initialWidth = keyboard->getWidth();
        editor.setBoundsConstrained({0, 0, 1166, 900});
        check(keyboard->getHeight() == initialHeight && keyboard->getWidth() > initialWidth,
              "Resizing the editor must change keyboard width without changing its height");
        editor.setBoundsConstrained({0, 0, 520, 180});
        check(editor.getHeight() >= keyboard->getBottom() && keyboard->getHeight() == initialHeight,
              "The minimum editor size must fit the full keyboard");
    }
    check(learnButton != nullptr, "Editor must contain a Learn button");
    if (learnButton != nullptr)
    {
        process(juce::MidiMessage::noteOn(1, 60, 0.8f));
        learnButton->setToggleState(true, juce::sendNotificationSync);
        process(juce::MidiMessage::noteOff(1, 60));
        process(juce::MidiMessage::noteOn(16, 61, 0.8f));
        process(juce::MidiMessage::noteOff(16, 61));
        check(processor.getDisplayedNoteChannels(60) == 1
                  && processor.getDisplayedNoteChannels(61) == 0x8000,
              "Learn must retain held and short notes after their note-off events");
        learnButton->setToggleState(false, juce::sendNotificationSync);
        process(juce::MidiMessage::noteOn(2, 62, 0.8f));
        process(juce::MidiMessage::noteOff(2, 62));
        check(processor.getDisplayedNoteChannels(60) == 1
                  && processor.getDisplayedNoteChannels(61) == 0x8000
                  && processor.getDisplayedNoteChannels(62) == 0,
              "Turning Learn off must retain learned notes but not latch new notes");
        learnButton->setToggleState(true, juce::sendNotificationSync);
        process(juce::MidiMessage::noteOn(2, 62, 0.8f));
        process(juce::MidiMessage::allNotesOff(2));
        check(processor.getDisplayedNoteChannels(60) == 1
                  && processor.getDisplayedNoteChannels(61) == 0x8000
                  && processor.getDisplayedNoteChannels(62) == 2,
              "Restarting Learn must add notes and retain them after all-notes-off");
        processor.releaseResources();
        check(processor.getDisplayedNoteChannels(62) == 2,
              "Stopping playback must not clear learned notes");
    }
    if (keyboard != nullptr && learnButton != nullptr)
    {
        const auto clickKey = [keyboard](int note)
        {
            const auto key = keyboard->getRectangleForKey(note);
            const juce::Point<float> position(key.getCentreX(), key.getBottom() - 3.0f);
            const auto time = juce::Time::getCurrentTime();
            const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(), position,
                                         juce::ModifierKeys::leftButtonModifier, 1.0f,
                                         0.0f, 0.0f, 0.0f, 0.0f, keyboard, keyboard,
                                         time, position, time, 1, false);
            keyboard->mouseDownOnKey(note, event);
        };
        learnButton->setToggleState(false, juce::sendNotificationSync);
        clickKey(64);
        check(processor.getDisplayedNoteChannels(64) != 0,
              "Clicking a key must add it to the selection");
        clickKey(64);
        check(processor.getDisplayedNoteChannels(64) == 0,
              "Clicking a selected key must remove it from the selection");

        learnButton->setToggleState(true, juce::sendNotificationSync);
        process(juce::MidiMessage::noteOn(1, 60, 0.8f));
        process(juce::MidiMessage::noteOn(2, 60, 0.8f));
        clickKey(60);
        check(processor.getDisplayedNoteChannels(60) == 3,
              "Deselecting a key must not hide MIDI notes that are still held");
        process(juce::MidiMessage::noteOff(1, 60));
        process(juce::MidiMessage::noteOff(2, 60));
        check(processor.getDisplayedNoteChannels(60) == 0,
              "Releasing a manually deselected key must not relearn it");
        process(juce::MidiMessage::noteOn(2, 60, 0.8f));
        process(juce::MidiMessage::noteOff(2, 60));
        check(processor.getDisplayedNoteChannels(60) == 2,
              "A new MIDI note-on must be able to learn a deselected key again");
    }
    check(clearButton != nullptr && clearButton->onClick,
          "Editor must contain a working Clear button");
    auto* learnIconButton = dynamic_cast<juce::DrawableButton*>(learnButton);
    auto* clearIconButton = dynamic_cast<juce::DrawableButton*>(clearButton);
    check(learnIconButton != nullptr && clearIconButton != nullptr
              && learnIconButton->getNormalImage() != nullptr
              && clearIconButton->getNormalImage() != nullptr,
          "Learn and Clear must both display their embedded SVG icons");
    if (learnIconButton != nullptr && clearIconButton != nullptr)
    {
        check(learnIconButton->getWidth() == 40 && learnIconButton->getHeight() == 40
                  && clearIconButton->getWidth() == 40 && clearIconButton->getHeight() == 40
                  && learnIconButton->getStyle() == juce::DrawableButton::ImageFitted
                  && clearIconButton->getStyle() == juce::DrawableButton::ImageFitted,
              "Learn and Clear must use matching 40x40 icon-only buttons");
        check(learnIconButton->getTooltip().isNotEmpty() && clearIconButton->getTooltip().isNotEmpty(),
              "Icon-only buttons must have tooltips");
    }
    if (clearButton != nullptr && clearButton->onClick && learnButton != nullptr)
    {
        process(juce::MidiMessage::noteOn(3, 65, 0.8f));
        clearButton->onClick();
        check(processor.getDisplayedNoteChannels(60) == 0
                  && processor.getDisplayedNoteChannels(61) == 0
                  && processor.getDisplayedNoteChannels(62) == 0
                  && processor.getDisplayedNoteChannels(65) == 4
                  && processor.isLearnEnabled(),
              "Clear must remove selected notes while preserving held MIDI and Learn mode");
        process(juce::MidiMessage::noteOff(3, 65));
        check(processor.getDisplayedNoteChannels(65) == 0,
              "Releasing a note held during Clear must not relearn it");
        process(juce::MidiMessage::noteOn(1, 66, 0.8f));
        process(juce::MidiMessage::noteOff(1, 66));
        processor.toggleLearnedNote(67);
        check(processor.getDisplayedNoteChannels(66) == 1
                  && processor.getDisplayedNoteChannels(67) == 1,
              "Notes must be selectable and learnable after Clear");
        learnButton->setToggleState(false, juce::sendNotificationSync);
        clearButton->onClick();
        check(processor.getDisplayedNoteChannels(66) == 0
                  && processor.getDisplayedNoteChannels(67) == 0,
              "Clear must also work while Learn is off");
    }

    juce::Button* outputLearn = nullptr;
    juce::Button* saveButton = nullptr;
    juce::Button* cancelButton = nullptr;
    juce::Button* upButton = nullptr;
    juce::Button* deleteButton = nullptr;
    juce::Button* ignoreOctave = nullptr;
    juce::TextEditor* title = nullptr;
    juce::ComboBox* inputChannel = nullptr;
    juce::ComboBox* outputChannel = nullptr;
    juce::Label* inputLabel = nullptr;
    juce::Label* outputLabel = nullptr;
    juce::ListBox* list = nullptr;
    for (auto* child : editor.getChildren())
    {
        if (auto* button = dynamic_cast<juce::Button*>(child))
        {
            if (button->getButtonText() == "Learn output") outputLearn = button;
            if (button->getButtonText() == "Save") saveButton = button;
            if (button->getButtonText() == "Cancel") cancelButton = button;
            if (button->getButtonText() == "Up") upButton = button;
            if (button->getButtonText() == "Delete") deleteButton = button;
            if (button->getButtonText() == "Ignore octave") ignoreOctave = button;
        }
        if (auto* candidate = dynamic_cast<juce::TextEditor*>(child))
            if (candidate->getName() == "Title") title = candidate;
        if (auto* candidate = dynamic_cast<juce::ComboBox*>(child))
        {
            if (candidate->getName() == "Input channel") inputChannel = candidate;
            if (candidate->getName() == "Output channel") outputChannel = candidate;
        }
        if (auto* candidate = dynamic_cast<juce::Label*>(child))
        {
            if (candidate->getText() == "Input channel") inputLabel = candidate;
            if (candidate->getText() == "Output channel") outputLabel = candidate;
        }
        if (auto* candidate = dynamic_cast<juce::ListBox*>(child))
            list = candidate;
    }
    check(outputLearn != nullptr && saveButton != nullptr && cancelButton != nullptr
              && upButton != nullptr && deleteButton != nullptr && title != nullptr
              && inputChannel != nullptr && outputChannel != nullptr && list != nullptr
              && inputLabel != nullptr && outputLabel != nullptr && ignoreOctave != nullptr,
          "Mapping editor must expose its list and editing controls");
    if (inputChannel != nullptr && outputChannel != nullptr && inputLabel != nullptr
        && outputLabel != nullptr && title != nullptr && saveButton != nullptr && list != nullptr)
    {
        check(inputLabel->getX() == outputLabel->getX()
                  && inputChannel->getX() == outputChannel->getX()
                  && inputChannel->getWidth() == outputChannel->getWidth()
                  && outputChannel->getY() >= inputChannel->getBottom()
                  && outputLabel->getY() == outputChannel->getY(),
              "Channel labels and dropdowns must align in separate rows");
        check(title->getWidth() <= 250 && title->getRight() <= list->getX()
                  && saveButton->getX() == list->getX()
                  && saveButton->getY() >= list->getBottom()
                  && saveButton->getBottom() <= editor.getHeight(),
              "The controls and list-adjacent save button must fit at the minimum editor size");
    }
    if (outputLearn != nullptr && saveButton != nullptr && cancelButton != nullptr
        && upButton != nullptr && deleteButton != nullptr && title != nullptr
        && inputChannel != nullptr && outputChannel != nullptr && list != nullptr
        && addButton != nullptr && learnButton != nullptr && ignoreOctave != nullptr)
    {
        check(! ignoreOctave->getToggleState(), "New mappings must default to exact octave matching");
        processor.toggleLearnedNote(60);
        title->setText("My chord");
        inputChannel->setSelectedId(3);
        outputChannel->setSelectedId(6);
        learnButton->setToggleState(true, juce::sendNotificationSync);
        outputLearn->setToggleState(true, juce::sendNotificationSync);
        check(! learnButton->getToggleState() && processor.isOutputLearnEnabled(),
              "Input and output learning must be mutually exclusive");
        process(juce::MidiMessage::noteOn(2, 67, 0.8f));
        process(juce::MidiMessage::noteOff(2, 67));
        ignoreOctave->setToggleState(true, juce::dontSendNotification);
        saveButton->onClick();
        auto saved = processor.getMappings();
        check(saved.size() == 1 && saved[0].title == "My chord"
                  && saved[0].inputChannel == 2 && saved[0].outputChannel == 5
                  && saved[0].inputNotes[60] && saved[0].outputNotes[67] && saved[0].ignoreInputOctave,
              "Save must commit the edited title, channels and keyboard selections");
        check(list->getSelectedRow() == 0, "A newly saved mapping must be selected");
        addButton->onClick();
        check(! ignoreOctave->getToggleState(), "Add must reset the ignore octave toggle");
        title->setText("Discarded");
        cancelButton->onClick();
        check(processor.getMappings().size() == 1,
              "Cancelling a new draft must not add a mapping");
        addButton->onClick();
        saveButton->onClick();
        check(processor.getMappings().size() == 2 && ! processor.getMappings()[1].isComplete(),
              "An incomplete mapping must be saveable");
        list->selectRow(1);
        upButton->onClick();
        check(! processor.getMappings()[0].isComplete(),
              "Moving a mapping up must change its priority");
        deleteButton->onClick();
        check(processor.getMappings().size() == 1 && processor.getMappings()[0].title == "My chord",
              "Delete must remove the selected mapping");
        auto* row = list->getComponentForRowNumber(0);
        juce::Button* rowEdit = nullptr;
        if (row != nullptr)
            for (auto* child : row->getChildren())
                if (auto* candidate = dynamic_cast<juce::Button*>(child))
                    if (candidate->getButtonText() == "Edit")
                        rowEdit = candidate;
        check(rowEdit != nullptr, "Each mapping row must have an Edit button");
        if (rowEdit != nullptr)
        {
            rowEdit->onClick();
            check(ignoreOctave->getToggleState(), "Editing must load the saved ignore octave setting");
            ignoreOctave->setToggleState(false, juce::dontSendNotification);
            title->setText("Cancelled edit");
            cancelButton->onClick();
            check(processor.getMappings()[0].title == "My chord" && processor.getMappings()[0].ignoreInputOctave,
                  "Cancelling an existing mapping edit must leave it unchanged");
        }
        addButton->onClick();
        title->setText("Stale draft");
        auto replacement = processor.getMappings();
        replacement[0].title = "Restored";
        processor.setMappings(replacement);
        saveButton->onClick();
        check(processor.getMappings().size() == 1 && processor.getMappings()[0].title == "Restored",
              "A stale draft must not overwrite state restored by the host");
    }

    {
        MidiMapperProcessor heldProcessor;
        heldProcessor.prepareToPlay(44100.0, 128);
        MidiMapperEditor heldEditor(heldProcessor);
        juce::Button* add = nullptr;
        juce::Button* cancel = nullptr;
        for (auto* child : heldEditor.getChildren())
            if (auto* button = dynamic_cast<juce::Button*>(child))
            {
                if (button->getButtonText() == "Add") add = button;
                if (button->getButtonText() == "Cancel") cancel = button;
            }
        check(add != nullptr && cancel != nullptr, "The editor must provide Add and Cancel");
        if (add != nullptr && cancel != nullptr)
        {
            juce::AudioBuffer<float> heldAudio(0, 128);
            juce::MidiBuffer heldMidi;
            heldMidi.addEvent(juce::MidiMessage::noteOn(2, 60, static_cast<juce::uint8>(90)), 0);
            heldMidi.addEvent(juce::MidiMessage::noteOn(7, 64, static_cast<juce::uint8>(90)), 1);
            heldMidi.addEvent(juce::MidiMessage::noteOn(1, 67, static_cast<juce::uint8>(90)), 2);
            heldMidi.addEvent(juce::MidiMessage::noteOff(1, 67), 3);
            heldProcessor.processBlock(heldAudio, heldMidi);
            add->onClick();
            const auto input = heldProcessor.getSelectedNotes(false);
            const auto output = heldProcessor.getSelectedNotes(true);
            check(input[60] && input[64] && ! input[67]
                      && std::count(input.begin(), input.end(), true) == 2 && input == output,
                  "Add must initialize both sides from currently held notes across channels");
            cancel->onClick();
            heldMidi.clear();
            heldMidi.addEvent(juce::MidiMessage::noteOff(2, 60), 0);
            heldMidi.addEvent(juce::MidiMessage::noteOff(7, 64), 1);
            heldProcessor.processBlock(heldAudio, heldMidi);
            add->onClick();
            const auto emptyInput = heldProcessor.getSelectedNotes(false);
            const auto emptyOutput = heldProcessor.getSelectedNotes(true);
            check(std::none_of(emptyInput.begin(), emptyInput.end(), [](bool note) { return note; })
                      && emptyInput == emptyOutput,
                  "Add without held notes must start with empty selections");
            cancel->onClick();
        }
    }
    {
        MidiMapperProcessor previewProcessor;
        previewProcessor.prepareToPlay(44100.0, 128);
        NoteMapping first;
        first.inputNotes[48] = true;
        first.outputNotes[60] = true;
        NoteMapping second;
        second.inputNotes[49] = true;
        second.outputNotes[62] = true;
        previewProcessor.setMappings({ first, second });
        MidiMapperEditor previewEditor(previewProcessor);
        juce::MidiKeyboardComponent* outputKeyboard = nullptr;
        juce::ListBox* previewList = nullptr;
        juce::Button* previewCancel = nullptr;
        for (auto* child : previewEditor.getChildren())
        {
            if (auto* candidate = dynamic_cast<juce::MidiKeyboardComponent*>(child))
                if (candidate->getName() == "Output keyboard")
                    outputKeyboard = candidate;
            if (auto* candidate = dynamic_cast<juce::ListBox*>(child))
                previewList = candidate;
            if (auto* candidate = dynamic_cast<juce::Button*>(child))
                if (candidate->getButtonText() == "Cancel")
                    previewCancel = candidate;
        }
        check(outputKeyboard != nullptr && outputKeyboard->isVisible() && previewList != nullptr
                  && previewList->getSelectedRow() == 0 && previewCancel != nullptr,
              "The output keyboard must remain visible outside edit mode");
        if (outputKeyboard != nullptr && previewList != nullptr && previewCancel != nullptr)
        {
            const auto keyColour = [outputKeyboard](int note)
            {
                const auto key = outputKeyboard->getRectangleForKey(note);
                const auto image = outputKeyboard->createComponentSnapshot(outputKeyboard->getLocalBounds());
                return image.getPixelAt(juce::roundToInt(key.getCentreX()),
                                        juce::roundToInt(key.getY() + key.getHeight() * 0.7f));
            };
            const auto tick = []
            {
                juce::Thread::sleep(50);
                juce::Timer::callPendingTimersSynchronously();
            };
            juce::AudioBuffer<float> previewAudio(0, 128);
            const auto play = [&](const juce::MidiMessage& message)
            {
                juce::MidiBuffer buffer;
                buffer.addEvent(message, 17);
                previewProcessor.processBlock(previewAudio, buffer);
                tick();
            };
            const auto editForRow = [previewList](int row)
            {
                if (auto* component = previewList->getComponentForRowNumber(row))
                    for (auto* child : component->getChildren())
                        if (auto* button = dynamic_cast<juce::Button*>(child))
                            if (button->getButtonText() == "Edit")
                                return button;
                return static_cast<juce::Button*>(nullptr);
            };
            auto* firstEdit = editForRow(0);
            auto* secondEdit = editForRow(1);
            check(firstEdit != nullptr && secondEdit != nullptr
                      && firstEdit->isVisible() && ! secondEdit->isVisible(),
                  "Only the selected row must show its Edit button");
            const auto unselectedColour = keyColour(60);
            check(keyColour(62) == unselectedColour, "Saved chords must not stay highlighted outside edit mode");
            previewList->selectRow(1);
            check(firstEdit != nullptr && secondEdit != nullptr
                      && ! firstEdit->isVisible() && secondEdit->isVisible(),
                  "Edit button visibility must follow manual selection");
            check(keyColour(60) == unselectedColour && keyColour(62) == unselectedColour,
                  "Selecting a mapping must not highlight its idle output chord");
            play(juce::MidiMessage::noteOn(1, 48, static_cast<juce::uint8>(90)));
            check(previewList->getSelectedRow() == 0 && firstEdit != nullptr && secondEdit != nullptr
                      && firstEdit->isVisible() && ! secondEdit->isVisible(),
                  "A matched note must select its mapping and reveal only its Edit button");
            const auto selectedColour = keyColour(60);
            check(selectedColour != unselectedColour && keyColour(62) == unselectedColour,
                  "The output keyboard must show playing notes, independently of the selected row");
            previewList->selectRow(1);
            play(juce::MidiMessage::noteOn(1, 48, static_cast<juce::uint8>(90)));
            check(previewList->getSelectedRow() == 0,
                  "A repeated note-on must follow its active mapping");
            play(juce::MidiMessage::noteOff(1, 48));
            play(juce::MidiMessage::noteOff(1, 48));
            check(keyColour(60) == unselectedColour, "Released output notes must stop being highlighted");
            previewList->selectRow(1);
            play(juce::MidiMessage::noteOn(1, 50, static_cast<juce::uint8>(90)));
            check(previewList->getSelectedRow() == -1 && firstEdit != nullptr && secondEdit != nullptr
                      && ! firstEdit->isVisible() && ! secondEdit->isVisible(),
                  "An unmatched note must clear the selection and hide the Edit buttons");
            play(juce::MidiMessage::noteOff(1, 50));
            check(previewList->getSelectedRow() == -1, "Note-off must not change the selection");
            juce::MidiBuffer mixed;
            mixed.addEvent(juce::MidiMessage::noteOn(1, 49, static_cast<juce::uint8>(90)), 0);
            mixed.addEvent(juce::MidiMessage::noteOn(1, 50, static_cast<juce::uint8>(90)), 1);
            previewProcessor.processBlock(previewAudio, mixed);
            tick();
            check(previewList->getSelectedRow() == -1, "The last note-on in a block must control selection");
            play(juce::MidiMessage::noteOff(1, 49));
            play(juce::MidiMessage::noteOff(1, 50));
            mixed.clear();
            mixed.addEvent(juce::MidiMessage::noteOn(1, 50, static_cast<juce::uint8>(90)), 0);
            mixed.addEvent(juce::MidiMessage::noteOn(1, 49, static_cast<juce::uint8>(90)), 1);
            previewProcessor.processBlock(previewAudio, mixed);
            tick();
            check(previewList->getSelectedRow() == 1, "A later matching note must select its mapping");
            play(juce::MidiMessage::noteOff(1, 49));
            play(juce::MidiMessage::noteOff(1, 50));
            play(juce::MidiMessage::controllerEvent(1, 1, 30));
            check(previewList->getSelectedRow() == 1, "Non-note messages must not clear the selection");

            const auto key = outputKeyboard->getRectangleForKey(60);
            const juce::Point<float> position(key.getCentreX(), key.getBottom() - 3.0f);
            const auto time = juce::Time::getCurrentTime();
            const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(), position,
                                         juce::ModifierKeys::leftButtonModifier, 1.0f,
                                         0.0f, 0.0f, 0.0f, 0.0f, outputKeyboard, outputKeyboard,
                                         time, position, time, 1, false);
            outputKeyboard->mouseDownOnKey(60, event);
            check(keyColour(60) == unselectedColour && ! previewProcessor.getSelectedNotes(true)[60],
                  "Clicking the output keyboard must not change notes outside edit mode");
            auto* edit = editForRow(1);
            check(edit != nullptr, "The selected mapping must have an Edit button");
            if (edit != nullptr)
            {
                edit->onClick();
                check(keyColour(62) == selectedColour, "The output keyboard must show the chord while editing");
                play(juce::MidiMessage::noteOn(1, 48, static_cast<juce::uint8>(90)));
                play(juce::MidiMessage::noteOff(1, 48));
                check(previewList->getSelectedRow() == 1,
                      "Incoming notes must not change the selected mapping while editing");
                outputKeyboard->mouseDownOnKey(60, event);
                check(keyColour(60) == selectedColour, "The output keyboard must show draft changes");
                previewCancel->onClick();
                check(outputKeyboard->isVisible() && keyColour(60) == unselectedColour
                          && keyColour(62) == unselectedColour,
                      "Exiting edit mode must clear idle draft notes from the output keyboard");
            }
            play(juce::MidiMessage::noteOn(1, 49, static_cast<juce::uint8>(90)));
            check(keyColour(62) == selectedColour, "The output keyboard must resume monitoring after editing");
            play(juce::MidiMessage::noteOff(1, 49));
            check(keyColour(62) == unselectedColour, "The output keyboard must clear after note-off");
            previewList->selectRow(0);
            juce::MidiBuffer pending;
            pending.addEvent(juce::MidiMessage::noteOn(1, 49, static_cast<juce::uint8>(90)), 0);
            previewProcessor.processBlock(previewAudio, pending);
            previewProcessor.setMappings({ second, first });
            tick();
            check(previewList->getSelectedRow() == 0,
                  "A pending match from an old mapping order must not select a different row");
        }
    }
    {
        MidiMapperProcessor closingProcessor;
        {
            MidiMapperEditor closingEditor(closingProcessor);
            for (auto* child : closingEditor.getChildren())
                if (auto* button = dynamic_cast<juce::Button*>(child))
                    if (button->getButtonText() == "Add")
                        button->onClick();
            closingProcessor.toggleLearnedNote(60);
            closingProcessor.toggleOutputNote(64);
        }
        check(! closingProcessor.getSelectedNotes(false)[60]
                  && ! closingProcessor.getSelectedNotes(true)[64],
              "Closing the editor during editing must discard the draft selections");
        juce::AudioBuffer<float> closingAudio(0, 128);
        juce::MidiBuffer closingMidi;
        closingProcessor.processBlock(closingAudio, closingMidi);
        closingMidi.clear();
        closingMidi.addEvent(juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(90)), 0);
        closingProcessor.processBlock(closingAudio, closingMidi);
        check(closingMidi.isEmpty(), "Closing the editor must end edit-mode passthrough");
    }
    {
        MidiMapperProcessor mapped;
        juce::AudioBuffer<float> silentAudio(0, 128);
        mapped.prepareToPlay(44100.0, 128);
        const auto render = [&](std::initializer_list<juce::MidiMessage> messages)
        {
            juce::MidiBuffer buffer;
            for (const auto& message : messages)
                buffer.addEvent(message, 17);
            mapped.processBlock(silentAudio, buffer);
            std::vector<juce::MidiMessage> result;
            for (const auto event : buffer)
                result.push_back(event.getMessage());
            return result;
        };
        NoteMapping incomplete;
        incomplete.inputNotes[60] = true;
        NoteMapping first;
        first.title = "First";
        first.inputChannel = 2;
        first.inputNotes[60] = true;
        first.inputNotes[61] = true;
        first.outputChannel = 4;
        first.outputNotes[64] = true;
        first.outputNotes[67] = true;
        NoteMapping second = first;
        second.ignoreInputOctave = true;
        second.title = "Second";
        second.outputNotes.fill(false);
        second.outputNotes[72] = true;
        mapped.setMappings({ incomplete, first, second });
        const auto initialPanic = render({});
        check(initialPanic.size() == 16
                  && std::all_of(initialPanic.begin(), initialPanic.end(),
                                 [](const auto& message) { return message.isAllSoundOff(); }),
              "Changing mappings must send all-sound-off on all channels");
        for (std::size_t channel = 0; channel < initialPanic.size(); ++channel)
            check(initialPanic[channel].getChannel() == static_cast<int>(channel + 1),
                  "Panic must address every MIDI channel exactly once");
        check(render({ juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(90)) }).empty(),
              "An unmatched input channel must not produce notes");
        const auto chord = render({ juce::MidiMessage::noteOn(2, 60, static_cast<juce::uint8>(90)) });
        check(chord.size() == 2 && chord[0].isNoteOn() && chord[0].getChannel() == 4
                  && chord[0].getNoteNumber() == 64 && chord[0].getVelocity() == 90
                  && chord[1].getNoteNumber() == 67,
              "The first complete matching mapping must emit its chord with input velocity");
        check(mapped.getOutputNoteChannels(64) == 8 && mapped.getOutputNoteChannels(67) == 8,
              "The output monitor must track mapped notes on their output channel");
        check(render({ juce::MidiMessage::noteOn(2, 61, static_cast<juce::uint8>(70)) }).empty(),
              "Overlapping triggers must not retrigger shared output notes");
        check(render({ juce::MidiMessage::noteOff(2, 60) }).empty(),
              "Shared output notes must remain on while another trigger is held");
        check(mapped.getOutputNoteChannels(64) == 8, "Shared output notes must remain visible while held");
        const auto released = render({ juce::MidiMessage::noteOff(2, 61) });
        check(released.size() == 2 && released[0].isNoteOff() && released[1].isNoteOff(),
              "Shared output notes must turn off when the final trigger is released");
        check(mapped.getOutputNoteChannels(64) == 0 && mapped.getOutputNoteChannels(67) == 0,
              "Released output notes must clear from the monitor");
        const auto control = render({ juce::MidiMessage::controllerEvent(3, 1, 45),
                                      juce::MidiMessage::programChange(3, 12) });
        check(control.size() == 2 && control[0].isController() && control[1].isProgramChange(),
              "Non-note MIDI must pass through unchanged");

        render({ juce::MidiMessage::noteOn(2, 60, static_cast<juce::uint8>(90)),
                 juce::MidiMessage::noteOn(2, 60, static_cast<juce::uint8>(90)) });
        check(render({ juce::MidiMessage::noteOff(2, 60) }).empty(),
              "Repeated note-ons must remain held until all matching note-offs");
        check(render({ juce::MidiMessage::noteOff(2, 60) }).size() == 2,
              "The final repeated note-off must release the chord");

        juce::MemoryBlock state;
        mapped.getStateInformation(state);
        MidiMapperProcessor restored;
        restored.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        auto restoredMaps = restored.getMappings();
        check(restoredMaps.size() == 3 && ! restoredMaps[0].isComplete()
                  && restoredMaps[0].inputChannel == 0 && restoredMaps[0].outputChannel == 0
                  && restoredMaps[1].title == "First" && restoredMaps[1].inputChannel == 2
                  && restoredMaps[1].inputNotes[61] && restoredMaps[1].outputChannel == 4
                  && restoredMaps[1].outputNotes[67] && ! restoredMaps[1].ignoreInputOctave
                  && restoredMaps[2].title == "Second" && restoredMaps[2].ignoreInputOctave,
              "Versioned JSON state must restore ordered complete and incomplete mappings");
        const char legacy[] =
            "{\"version\":1,\"maps\":[{\"title\":\"legacy\",\"input\":{\"channel\":null,\"notes\":[60]},"
            "\"output\":{\"channel\":null,\"notes\":[64]}}]}";
        MidiMapperProcessor legacyProcessor;
        legacyProcessor.setStateInformation(legacy, static_cast<int>(sizeof(legacy) - 1));
        const auto legacyMaps = legacyProcessor.getMappings();
        check(legacyMaps.size() == 1 && ! legacyMaps[0].ignoreInputOctave && legacyMaps[0].inputNotes[60],
              "Existing project state must load with ignore octave disabled");
        const char invalidOctave[] =
            "{\"version\":1,\"maps\":[{\"title\":\"bad\",\"input\":{\"channel\":null,\"notes\":[60],"
            "\"ignoreOctave\":1},\"output\":{\"channel\":null,\"notes\":[64]}}]}";
        legacyProcessor.setStateInformation(invalidOctave, static_cast<int>(sizeof(invalidOctave) - 1));
        check(legacyProcessor.getMappings().size() == 1 && legacyProcessor.getMappings()[0].title == "legacy",
              "Invalid octave settings must not replace existing mappings");
        const char invalid[] = "{\"version\":2,\"maps\":[]}";
        restored.setStateInformation(invalid, static_cast<int>(sizeof(invalid) - 1));
        check(restored.getMappings().size() == 3,
              "Invalid or unsupported state must not replace existing mappings");
        const char invalidChannel[] =
            "{\"version\":1,\"maps\":[{\"title\":\"bad\",\"input\":{\"channel\":17,\"notes\":[60]},"
            "\"output\":{\"channel\":null,\"notes\":[64]}}]}";
        restored.setStateInformation(invalidChannel, static_cast<int>(sizeof(invalidChannel) - 1));
        check(restored.getMappings().size() == 3,
              "Out-of-range channels must not replace the previous state");

        mapped.setEditing(true);
        auto editing = render({ juce::MidiMessage::noteOn(7, 62, static_cast<juce::uint8>(80)) });
        check(editing.size() == 17 && editing.back().isNoteOn() && editing.back().getChannel() == 7,
              "Entering edit mode must panic and pass incoming notes through");
        render({ juce::MidiMessage::noteOn(7, 62, static_cast<juce::uint8>(80)) });
        mapped.setEditing(false);
        const auto editRelease = render({ juce::MidiMessage::noteOff(7, 62) });
        check(editRelease.size() == 1 && editRelease[0].isNoteOff(),
              "A note passed through while editing must still be released after cancelling");
        check(mapped.getOutputNoteChannels(62) == 64,
              "Repeated passthrough notes must remain visible until the last release");
        render({ juce::MidiMessage::noteOff(7, 62) });
        check(mapped.getOutputNoteChannels(62) == 0,
              "The output monitor must clear after the last passthrough release");

        first.inputChannel = 0;
        first.outputChannel = 0;
        mapped.setMappings({ first });
        render({});
        const auto sameChannel = render({ juce::MidiMessage::noteOn(9, 60, static_cast<juce::uint8>(60)) });
        check(sameChannel.size() == 2 && sameChannel[0].getChannel() == 9,
              "Any input and same-as-input output must use the incoming channel");
        render({ juce::MidiMessage::noteOn(10, 60, static_cast<juce::uint8>(60)) });
        check(mapped.getOutputNoteChannels(64) == 0x300,
              "The output monitor must track a note on multiple channels");
        render({ juce::MidiMessage::noteOff(10, 60) });
        check(mapped.getOutputNoteChannels(64) == 0x100,
              "Releasing one output channel must not clear the others");
        mapped.setMappings({ first });
        const auto changedPanic = render({});
        check(changedPanic.size() == 16 && render({ juce::MidiMessage::noteOff(9, 60) }).empty(),
              "Updating mappings must panic and clear active routing");
        check(mapped.getOutputNoteChannels(64) == 0 && mapped.getOutputNoteChannels(67) == 0,
              "Panic must clear the output monitor");
        juce::MidiBuffer timed;
        timed.addEvent(juce::MidiMessage::noteOn(9, 60, static_cast<juce::uint8>(42)), 11);
        timed.addEvent(juce::MidiMessage::noteOff(9, 60), 57);
        mapped.processBlock(silentAudio, timed);
        int onCount = 0, offCount = 0;
        for (const auto event : timed)
        {
            const auto message = event.getMessage();
            if (message.isNoteOn() && event.samplePosition == 11 && message.getVelocity() == 42)
                ++onCount;
            if (message.isNoteOff() && event.samplePosition == 57)
                ++offCount;
        }
        check(onCount == 2 && offCount == 2,
              "Mapped notes must preserve sample offsets and input velocity");
        check(render({ juce::MidiMessage::noteOn(9, 48, static_cast<juce::uint8>(90)) }).empty(),
              "Exact octave matching must not match other octaves");
        first.ignoreInputOctave = true;
        first.inputChannel = 2;
        first.outputChannel = 4;
        second.inputChannel = 2;
        mapped.setMappings({ first, second });
        render({});
        check(render({ juce::MidiMessage::noteOn(3, 0, static_cast<juce::uint8>(90)) }).empty()
                  && render({ juce::MidiMessage::noteOn(2, 2, static_cast<juce::uint8>(90)) }).empty(),
              "Ignore octave must still respect channel and pitch class");
        const auto low = render({ juce::MidiMessage::noteOn(2, 0, static_cast<juce::uint8>(90)) });
        check(low.size() == 2 && low[0].getNoteNumber() == 64 && low[1].getNoteNumber() == 67,
              "Ignore octave must match the lowest octave without transposing the first matching chord");
        check(render({ juce::MidiMessage::noteOn(2, 120, static_cast<juce::uint8>(90)) }).empty()
                  && render({ juce::MidiMessage::noteOff(2, 0) }).empty(),
              "Different octaves must share output notes until the final release");
        check(render({ juce::MidiMessage::noteOff(2, 120) }).size() == 2,
              "Releasing the final octave must release the chord");
    }
    return failures == 0 ? 0 : 1;
}
