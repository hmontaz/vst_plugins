#include "MidiTestSupport.h"
#include "../Source/PluginEditor.h"
#include "../Source/EditorColours.h"
#include "../Source/EditorSizes.h"
#include <algorithm>
#include <memory>

void runPluginEditorTests(TestContext& check)
{
    {
        auto layoutProcessor = std::make_unique<MidiMapperProcessor>();
        layoutProcessor->setEditorSize(820, 420);
        auto layout = std::make_unique<MidiMapperEditor>(*layoutProcessor);
        juce::ComboBox* sound = nullptr;
        juce::ComboBox* outputChannel = nullptr;
        juce::Label* soundLabel = nullptr;
        juce::Label* status = nullptr;
        juce::Button* add = nullptr;
        juce::DrawableButton* inputMonitor = nullptr;
        juce::DrawableButton* mappingMonitor = nullptr;
        std::array<juce::DrawableButton*, 4> mappingButtons {};
        juce::ListBox* list = nullptr;
        for (auto* child : layout->getChildren())
        {
            if (auto* box = dynamic_cast<juce::ComboBox*>(child))
            {
                if (box->getName() == "Sound") sound = box;
                if (box->getName() == "Output channel") outputChannel = box;
            }
            if (auto* label = dynamic_cast<juce::Label*>(child))
            {
                if (label->getText() == "Sound") soundLabel = label;
                if (label->getName() == "Status") status = label;
            }
            if (auto* button = dynamic_cast<juce::Button*>(child))
                if (button->getButtonText() == "Add") add = button;
            if (auto* button = dynamic_cast<juce::DrawableButton*>(child))
            {
                if (button->getButtonText() == "Monitor input") inputMonitor = button;
                if (button->getButtonText() == "Monitor") mappingMonitor = button;
                if (button->getButtonText() == "Add") mappingButtons[0] = button;
                if (button->getButtonText() == "Delete") mappingButtons[1] = button;
                if (button->getButtonText() == "Up") mappingButtons[2] = button;
                if (button->getButtonText() == "Down") mappingButtons[3] = button;
            }
            if (auto* candidate = dynamic_cast<juce::ListBox*>(child))
                list = candidate;
        }
        check(sound != nullptr && soundLabel != nullptr && outputChannel != nullptr
                  && status != nullptr && add != nullptr && list != nullptr
                  && inputMonitor != nullptr && mappingMonitor != nullptr,
              "The sound selector and mapping controls must exist");
        if (sound != nullptr && soundLabel != nullptr && outputChannel != nullptr
            && status != nullptr && add != nullptr && list != nullptr
            && inputMonitor != nullptr && mappingMonitor != nullptr)
        {
            for (auto* button : mappingButtons)
                check(button != nullptr && button->getNormalImage() != nullptr && button->getTooltip().isNotEmpty(),
                      "Mapping actions must have accessible icons and tooltips");
            check(inputMonitor->getToggleState(), "New instances must show input monitoring enabled");
            add->onClick();
            for (const auto size : { juce::Point<int> { 820, 420 }, { 1100, 500 }, { 1470, 1000 } })
            {
                layout->setBoundsConstrained({ 0, 0, size.x, size.y });
                check(sound->isVisible() && soundLabel->isVisible()
                          && soundLabel->getY() == sound->getY()
                          && soundLabel->getRight() <= sound->getX()
                          && sound->getBottom() <= EditorSizes::inputHeading.getY()
                          && sound->getRight() <= inputMonitor->getX()
                          && sound->getY() == inputMonitor->getY()
                          && sound->getHeight() == inputMonitor->getHeight()
                          && inputMonitor->getBottom() <= EditorSizes::inputHeading.getY()
                          && inputMonitor->getRight() <= list->getX(),
                      "The sound menu must remain above MIDI Input without overlapping the mapping list");
                check(mappingMonitor->getX() >= list->getX() && mappingMonitor->getRight() <= list->getRight()
                          && mappingMonitor->getBottom() <= list->getY(),
                      "The mapping monitor must remain next to the mapping action buttons");
                check(! inputMonitor->isEnabled(), "Input monitoring must not change during mapping edits");
                check(outputChannel->isVisible() && outputChannel->getBottom() <= status->getY(),
                      "The minimum editor height must fit the mapping controls above the status bar");
            }
        }
    }

    {
        auto monitored = std::make_unique<MidiMapperProcessor>();
        monitored->setInputMonitorEnabled(false);
        monitored->prepareToPlay(1000.0, 128);
        NoteMapping first;
        first.inputNotes[60] = true;
        first.outputNotes[64] = true;
        NoteMapping second;
        second.inputNotes[61] = true;
        second.outputNotes[67] = true;
        monitored->setMappings({ first, second });
        auto monitorEditor = std::make_unique<MidiMapperEditor>(*monitored);
        juce::ListBox* list = nullptr;
        juce::DrawableButton* monitor = nullptr;
        juce::DrawableButton* inputMonitor = nullptr;
        juce::DrawableButton* latch = nullptr;
        juce::MidiKeyboardComponent* inputKeyboard = nullptr;
        juce::MidiKeyboardComponent* outputKeyboard = nullptr;
        for (auto* child : monitorEditor->getChildren())
        {
            if (auto* candidate = dynamic_cast<juce::ListBox*>(child))
                list = candidate;
            if (auto* candidate = dynamic_cast<juce::MidiKeyboardComponent*>(child))
            {
                if (candidate->getName() == "Input keyboard") inputKeyboard = candidate;
                if (candidate->getName() == "Output keyboard") outputKeyboard = candidate;
            }
            if (auto* candidate = dynamic_cast<juce::DrawableButton*>(child))
            {
                if (candidate->getButtonText() == "Monitor") monitor = candidate;
                if (candidate->getButtonText() == "Monitor input") inputMonitor = candidate;
                if (candidate->getButtonText() == "Latch") latch = candidate;
            }
        }
        check(list != nullptr && monitor != nullptr && inputMonitor != nullptr && latch != nullptr
                  && monitor->getNormalImage() != nullptr && latch->getNormalImage() != nullptr
                  && inputMonitor->getNormalImage() != nullptr && inputMonitor->getTooltip().isNotEmpty()
                  && monitor->getTooltip().isNotEmpty() && latch->getTooltip().isNotEmpty(),
              "Latch and monitor must have accessible icon buttons");
        check(inputKeyboard != nullptr && outputKeyboard != nullptr, "Both keyboards must be present");
        if (monitor != nullptr && list != nullptr)
        {
            const auto nextToList = [&]
            {
                return monitor->getX() >= list->getX() && monitor->getRight() <= list->getRight()
                    && monitor->getBottom() <= list->getY();
            };
            check(nextToList(), "Mapping monitor must be positioned next to the list");
            monitorEditor->setBoundsConstrained({ 0, 0, 1200, 700 });
            check(nextToList(), "Mapping monitor must remain next to the list after resizing");
        }
        juce::AudioBuffer<float> audio(0, 128);
        const auto render = [&](std::initializer_list<juce::MidiMessage> input = {})
        {
            juce::MidiBuffer buffer;
            for (const auto& message : input)
                buffer.addEvent(message, 17);
            monitored->processBlock(audio, buffer);
            std::vector<juce::MidiMessage> result;
            for (const auto event : buffer)
                result.push_back(event.getMessage());
            return result;
        };
        render();
        if (list != nullptr && monitor != nullptr)
        {
            monitor->setToggleState(true, juce::sendNotificationSync);
            list->selectRow(1);
            check(render().empty(), "Programmatic row selection must not audition");
            auto* row = list->getComponentForRowNumber(1);
            auto* target = row != nullptr ? row->getParentComponent() : nullptr;
            check(target != nullptr, "The selected mapping row must be clickable");
            if (target != nullptr)
            {
                const juce::Point<float> position(10.0f, 10.0f);
                const auto time = juce::Time::getCurrentTime();
                const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(), position,
                                             juce::ModifierKeys::leftButtonModifier, 1.0f,
                                             0.0f, 0.0f, 0.0f, 0.0f, target, target,
                                             time, position, time, 1, false);
                target->mouseDown(event);
                target->mouseUp(event);
                const auto played = render();
                check(played.size() == 1 && played[0].isNoteOn() && played[0].getNoteNumber() == 67,
                      "Clicking an already-selected mapping must audition it");
            }
            monitor->setToggleState(false, juce::sendNotificationSync);
            render();
            monitor->setToggleState(true, juce::sendNotificationSync);
            list->keyPressed(juce::KeyPress(juce::KeyPress::upKey));
            const auto played = render();
            check(played.size() == 1 && played[0].isNoteOn() && played[0].getNoteNumber() == 64,
                  "Keyboard row selection must audition the selected mapping");
            monitor->setToggleState(false, juce::sendNotificationSync);
            render();
            monitor->setToggleState(true, juce::sendNotificationSync);
            render({ juce::MidiMessage::noteOn(1, 61, static_cast<juce::uint8>(90)) });
            for (int attempt = 0; attempt < 20 && list->getSelectedRow() != 1; ++attempt)
            {
                juce::Thread::sleep(20);
                juce::Timer::callPendingTimersSynchronously();
            }
            check(list->getSelectedRow() == 1, "Incoming MIDI must still select its matching row");
            const auto released = render({ juce::MidiMessage::noteOff(1, 61) });
            check(released.size() == 1 && released[0].isNoteOff() && render().empty(),
                  "MIDI-driven selection must not trigger an audition");
        }
        if (inputMonitor != nullptr && monitor != nullptr)
        {
            inputMonitor->setToggleState(true, juce::sendNotificationSync);
            check(monitored->isInputMonitorEnabled() && monitored->isMonitorEnabled(),
                  "Input and mapping monitors must be independently selectable");
            render();
            if (list != nullptr)
            {
                list->keyPressed(juce::KeyPress(juce::KeyPress::upKey));
                const auto played = render();
                check(played.size() == 1 && played[0].isNoteOn() && played[0].getNoteNumber() == 64,
                      "Mapping selection must still audition while input monitoring is enabled");
            }
        }
        monitorEditor->setBoundsConstrained({ 0, 0, 1200, 700 });
        juce::MemoryBlock state;
        monitored->getStateInformation(state);
        auto restored = std::make_unique<MidiMapperProcessor>();
        restored->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        auto restoredEditor = std::make_unique<MidiMapperEditor>(*restored);
        check(restoredEditor->getWidth() == 1200 && restoredEditor->getHeight() == 700,
              "Reopening an editor must restore the saved dimensions");
        juce::DrawableButton* restoredInputMonitor = nullptr;
        for (auto* child : restoredEditor->getChildren())
            if (auto* button = dynamic_cast<juce::DrawableButton*>(child))
                if (button->getButtonText() == "Monitor input") restoredInputMonitor = button;
        check(restoredInputMonitor != nullptr && restoredInputMonitor->getToggleState(),
              "Reopening the editor must show the saved input monitor state");
        monitored->setInputMonitorEnabled(false);
        monitored->setEditorSize(1300, 800);
        monitored->getStateInformation(state);
        restored->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        for (int attempt = 0; attempt < 20 && restoredEditor->getWidth() != 1300; ++attempt)
        {
            juce::Thread::sleep(20);
            juce::Timer::callPendingTimersSynchronously();
        }
        check(restoredEditor->getWidth() == 1300 && restoredEditor->getHeight() == 800,
              "Loading project state must update the size of an open editor");
        check(restoredInputMonitor != nullptr && ! restoredInputMonitor->getToggleState(),
              "Loading project state must update the open input monitor button");
    }

    MidiMapperProcessor processor;
    juce::AudioBuffer<float> audio(0, 128);
    juce::MidiBuffer midi;
    const auto process = [&](const juce::MidiMessage& message)
    {
        processPassthrough(check, processor, audio, midi, message);
    };

    processor.prepareToPlay(44100.0, 128);
    processor.setEditing(true);
    processor.processBlock(audio, midi);
    midi.clear();
    processor.releaseResources();

    MidiMapperEditor editor(processor);
    juce::MidiKeyboardComponent* keyboard = nullptr;
    juce::MidiKeyboardComponent* outputKeyboard = nullptr;
    juce::Button* learnButton = nullptr;
    juce::Button* clearButton = nullptr;
    juce::Button* addButton = nullptr;
    juce::Label* status = nullptr;
    for (auto* child : editor.getChildren())
    {
        if (auto* candidate = dynamic_cast<juce::MidiKeyboardComponent*>(child))
        {
            if (candidate->getName() == "Input keyboard")
                keyboard = candidate;
            else if (candidate->getName() == "Output keyboard")
                outputKeyboard = candidate;
        }
        if (auto* candidate = dynamic_cast<juce::Button*>(child))
        {
            if (candidate->getButtonText() == "Learn")
                learnButton = candidate;
            else if (candidate->getButtonText() == "Clear")
                clearButton = candidate;
            else if (candidate->getButtonText() == "Add")
                addButton = candidate;
        }
        if (auto* candidate = dynamic_cast<juce::Label*>(child))
            if (candidate->getName() == "Status") status = candidate;
    }
    check(addButton != nullptr && addButton->onClick, "Editor must contain an Add button");
    if (addButton != nullptr && addButton->onClick)
        addButton->onClick();
    check(keyboard != nullptr, "Editor must contain a keyboard");
    check(outputKeyboard != nullptr, "Editor must contain an output keyboard");
    if (keyboard != nullptr && outputKeyboard != nullptr)
    {
        const auto initialBounds = editor.getBounds();
        const auto scrollAndCheck = [&](juce::MidiKeyboardComponent& source,
                                        juce::MidiKeyboardComponent& destination, int note)
        {
            const auto previous = source.getLowestVisibleKey();
            source.setLowestVisibleKey(note);
            source.dispatchPendingMessages();
            check(source.getLowestVisibleKey() != previous
                      && destination.getLowestVisibleKey() == source.getLowestVisibleKey(),
                  "Scrolling either keyboard must update the other keyboard's visible range");
            destination.dispatchPendingMessages();
        };
        scrollAndCheck(*keyboard, *outputKeyboard, 12);
        scrollAndCheck(*outputKeyboard, *keyboard, 24);
        scrollAndCheck(*keyboard, *outputKeyboard, 0);
        scrollAndCheck(*outputKeyboard, *keyboard, 127);
        editor.setBoundsConstrained({0, 0, 1470, 420});
        keyboard->dispatchPendingMessages();
        outputKeyboard->dispatchPendingMessages();
        check(keyboard->getLowestVisibleKey() == outputKeyboard->getLowestVisibleKey(),
              "Resizing near the end of the range must keep both keyboards aligned");
        editor.setBounds(initialBounds);
        keyboard->dispatchPendingMessages();
        outputKeyboard->dispatchPendingMessages();
        keyboard->setLowestVisibleKey(48);
        keyboard->dispatchPendingMessages();
        outputKeyboard->dispatchPendingMessages();
    }
    if (keyboard != nullptr)
    {
        const auto initialHeight = keyboard->getHeight();
        const auto initialWidth = keyboard->getWidth();
        const auto initialEditorHeight = editor.getHeight();
        editor.setBoundsConstrained({0, 0, 1166, initialEditorHeight * 2});
        check(editor.getHeight() == initialEditorHeight * 2
                  && keyboard->getHeight() == initialHeight && keyboard->getWidth() > initialWidth,
              "The editor must resize to twice its initial height without changing keyboard height");
        editor.setBoundsConstrained({0, 0, 1166, initialEditorHeight * 3});
        check(editor.getHeight() == initialEditorHeight * 2,
              "The editor height must be limited to twice its initial height");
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
        check(status != nullptr && status->getText() == "Input selection cleared",
              "Clearing input notes must show a confirmation");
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
    juce::Button* outputClear = nullptr;
    juce::Button* saveButton = nullptr;
    juce::Button* cancelButton = nullptr;
    juce::Button* upButton = nullptr;
    juce::Button* downButton = nullptr;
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
            if (button->getButtonText() == "Clear output") outputClear = button;
            if (button->getButtonText() == "Save") saveButton = button;
            if (button->getButtonText() == "Cancel") cancelButton = button;
            if (button->getButtonText() == "Up") upButton = button;
            if (button->getButtonText() == "Down") downButton = button;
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
    check(outputLearn != nullptr && outputClear != nullptr && saveButton != nullptr && cancelButton != nullptr
              && upButton != nullptr && downButton != nullptr && deleteButton != nullptr && title != nullptr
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
    if (outputLearn != nullptr && outputClear != nullptr && saveButton != nullptr && cancelButton != nullptr
        && upButton != nullptr && downButton != nullptr && deleteButton != nullptr && title != nullptr && status != nullptr
        && inputChannel != nullptr && outputChannel != nullptr && list != nullptr
        && addButton != nullptr && learnButton != nullptr && ignoreOctave != nullptr)
    {
        check(! ignoreOctave->getToggleState(), "New mappings must default to exact octave matching");
        outputClear->onClick();
        check(status->getText() == "Output selection cleared",
              "Clearing output notes must show a confirmation");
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
        check(status->getText() == "Mapping saved", "Saving a mapping must show a confirmation");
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
        check(status->getText() == "Edit cancelled", "Cancelling an edit must show a confirmation");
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
        check(status->getText() == "Mapping moved up", "Moving a mapping up must show a confirmation");
        downButton->onClick();
        check(status->getText() == "Mapping moved down", "Moving a mapping down must show a confirmation");
        deleteButton->onClick();
        check(status->getText() == "Mapping deleted", "Deleting a mapping must show a confirmation");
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
        check(status->getText() == "Mappings changed; draft discarded.",
              "A failed save must show an error instead of a confirmation");
        list->selectRow(0);
        deleteButton->onClick();
        check(processor.getMappings().empty() && status->getText() == "Mappings changed; draft discarded.",
              "A later successful action must not replace an unresolved error");
        addButton->onClick();
        check(status->getText().isEmpty(), "Starting a new edit must clear the previous error");
        cancelButton->onClick();
    }

    {
        auto draftProcessorStorage = std::make_unique<MidiMapperProcessor>();
        auto& draftProcessor = *draftProcessorStorage;
        draftProcessor.prepareToPlay(44100.0, 128);
        MidiMapperEditor draftEditor(draftProcessor);
        juce::ListBox* draftList = nullptr;
        juce::MidiKeyboardComponent* draftInput = nullptr;
        juce::MidiKeyboardComponent* draftOutput = nullptr;
        juce::TextEditor* draftTitle = nullptr;
        juce::Button* draftAdd = nullptr;
        juce::Button* draftCancel = nullptr;
        juce::Button* draftLearn = nullptr;
        juce::Button* draftIgnoreOctave = nullptr;
        for (auto* child : draftEditor.getChildren())
        {
            if (auto* candidate = dynamic_cast<juce::ListBox*>(child))
                draftList = candidate;
            if (auto* candidate = dynamic_cast<juce::MidiKeyboardComponent*>(child))
            {
                if (candidate->getName() == "Input keyboard") draftInput = candidate;
                if (candidate->getName() == "Output keyboard") draftOutput = candidate;
            }
            if (auto* candidate = dynamic_cast<juce::TextEditor*>(child))
                if (candidate->getName() == "Title") draftTitle = candidate;
            if (auto* candidate = dynamic_cast<juce::Button*>(child))
            {
                if (candidate->getButtonText() == "Add") draftAdd = candidate;
                if (candidate->getButtonText() == "Cancel") draftCancel = candidate;
                if (candidate->getButtonText() == "Learn") draftLearn = candidate;
                if (candidate->getButtonText() == "Ignore octave") draftIgnoreOctave = candidate;
            }
        }
        check(draftList != nullptr && draftInput != nullptr && draftOutput != nullptr && draftTitle != nullptr
                  && draftAdd != nullptr && draftCancel != nullptr && draftLearn != nullptr && draftIgnoreOctave != nullptr,
              "Draft preview tests require the mapping controls");
        if (draftList != nullptr && draftInput != nullptr && draftOutput != nullptr && draftTitle != nullptr
            && draftAdd != nullptr && draftCancel != nullptr && draftLearn != nullptr && draftIgnoreOctave != nullptr)
        {
            const auto rowLabel = [draftList](int row)
            {
                if (auto* component = draftList->getComponentForRowNumber(row))
                    return component->getName();
                return juce::String();
            };
            const auto clickKey = [](juce::MidiKeyboardComponent& keyboardComponent, int note)
            {
                const auto key = keyboardComponent.getRectangleForKey(note);
                const juce::Point<float> position(key.getCentreX(), key.getBottom() - 3.0f);
                const auto time = juce::Time::getCurrentTime();
                const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(), position,
                                             juce::ModifierKeys::leftButtonModifier, 1.0f,
                                             0.0f, 0.0f, 0.0f, 0.0f, &keyboardComponent, &keyboardComponent,
                                             time, position, time, 1, false);
                keyboardComponent.mouseDownOnKey(note, event);
            };
            const auto triangle = juce::String::charToString(static_cast<juce::juce_wchar>(0x25b6));
            draftAdd->onClick();
            check(draftList->getListBoxModel()->getNumRows() == 1 && draftList->getSelectedRow() == 0
                      && rowLabel(0) == "(No input) " + triangle + " (No output)"
                      && draftProcessor.getMappings().empty(),
                  "Adding without held notes must show an uncommitted empty draft row");
            clickKey(*draftInput, 60);
            clickKey(*draftOutput, 64);
            check(rowLabel(0) == "C4 " + triangle + " E4",
                  "Clicking either keyboard must update the draft row");
            draftIgnoreOctave->setToggleState(true, juce::sendNotificationSync);
            check(rowLabel(0) == "C " + triangle + " E4",
                  "Changing Ignore octave must update the draft row");
            draftTitle->setText("Draft title", false);
            draftTitle->onTextChange();
            check(rowLabel(0) == "Draft title", "Editing the title must update the draft row");
            draftTitle->setText({}, false);
            draftTitle->onTextChange();
            draftLearn->setToggleState(true, juce::sendNotificationSync);
            juce::AudioBuffer<float> draftAudio(0, 128);
            juce::MidiBuffer draftMidi;
            draftMidi.addEvent(juce::MidiMessage::noteOn(1, 62, static_cast<juce::uint8>(90)), 0);
            draftProcessor.processBlock(draftAudio, draftMidi);
            for (int attempt = 0; attempt < 20 && rowLabel(0) != "(C | D) " + triangle + " E4"; ++attempt)
            {
                juce::Thread::sleep(50);
                juce::Timer::callPendingTimersSynchronously();
            }
            check(rowLabel(0) == "(C | D) " + triangle + " E4",
                  "MIDI-learned notes must update the draft row");
            juce::MemoryBlock state;
            draftProcessor.getStateInformation(state);
            auto restored = std::make_unique<MidiMapperProcessor>();
            restored->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
            check(restored->getMappings().empty(), "An unsaved draft must not enter the serialized state");
            draftCancel->onClick();
            check(draftList->getListBoxModel()->getNumRows() == 0 && draftProcessor.getMappings().empty(),
                  "Cancelling a new draft must remove its list row without saving it");
        }
    }

    {
        MidiMapperProcessor switchProcessor;
        NoteMapping first, second;
        first.title = "First";
        first.inputNotes[60] = true;
        first.outputNotes[64] = true;
        second.title = "Second";
        second.inputNotes[62] = true;
        second.outputNotes[65] = true;
        switchProcessor.setMappings({ first, second });
        MidiMapperEditor switchEditor(switchProcessor);
        juce::ListBox* switchList = nullptr;
        juce::TextEditor* switchTitle = nullptr;
        juce::Label* switchStatus = nullptr;
        juce::Button* switchAdd = nullptr;
        juce::Button* switchCancel = nullptr;
        for (auto* child : switchEditor.getChildren())
        {
            if (auto* candidate = dynamic_cast<juce::ListBox*>(child))
                switchList = candidate;
            if (auto* candidate = dynamic_cast<juce::TextEditor*>(child))
                if (candidate->getName() == "Title") switchTitle = candidate;
            if (auto* candidate = dynamic_cast<juce::Label*>(child))
                if (candidate->getName() == "Status") switchStatus = candidate;
            if (auto* candidate = dynamic_cast<juce::Button*>(child))
            {
                if (candidate->getButtonText() == "Add") switchAdd = candidate;
                if (candidate->getButtonText() == "Cancel") switchCancel = candidate;
            }
        }
        check(switchList != nullptr && switchTitle != nullptr && switchStatus != nullptr
                  && switchAdd != nullptr && switchCancel != nullptr,
              "Mapping switch tests require the list, status bar and editing controls");
        if (switchList != nullptr && switchTitle != nullptr && switchStatus != nullptr
            && switchAdd != nullptr && switchCancel != nullptr)
        {
            check(switchStatus->isVisible() && switchStatus->getBottom() == switchEditor.getHeight()
                      && switchStatus->getY() >= switchList->getBottom(),
                  "The status bar must be visible at the bottom without overlapping the list");
            check(switchStatus->getFont().getHeight() < 15.0f,
                  "Status messages must use a smaller font");
            const auto initialListHeight = switchList->getHeight();
            const auto initialEditorHeight = switchEditor.getHeight();
            switchEditor.setBoundsConstrained({0, 0, switchEditor.getWidth(), initialEditorHeight * 2});
            check(switchList->getHeight() == initialListHeight + initialEditorHeight
                      && switchStatus->getBottom() == switchEditor.getHeight()
                      && switchStatus->getY() >= switchList->getBottom(),
                  "Vertical resizing must expand the list and keep the status bar at the bottom");
            switchEditor.setBoundsConstrained({0, 0, switchEditor.getWidth(), initialEditorHeight});
            const auto clickRow = [&](int row, bool doubleClick)
            {
                auto* content = switchList->getComponentForRowNumber(row);
                auto* target = content != nullptr ? content->getParentComponent() : nullptr;
                check(target != nullptr && target->isEnabled(), "Mapping rows must remain clickable while editing");
                if (target == nullptr || ! target->isEnabled())
                    return;
                const juce::Point<float> position(10.0f, 10.0f);
                const auto time = juce::Time::getCurrentTime();
                const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(), position,
                                             juce::ModifierKeys::leftButtonModifier, 1.0f,
                                             0.0f, 0.0f, 0.0f, 0.0f, target, target,
                                             time, position, time, doubleClick ? 2 : 1, false);
                target->mouseDown(event);
                target->mouseUp(event);
                if (doubleClick)
                    target->mouseDoubleClick(event);
            };
            clickRow(0, true);
            check(switchTitle->isVisible() && switchTitle->getText() == "First",
                  "Double-clicking a row must open it for editing");
            switchTitle->setText("First edited");
            if (switchTitle->onTextChange) switchTitle->onTextChange();
            auto* firstDraftRow = switchList->getComponentForRowNumber(0);
            check(firstDraftRow != nullptr && firstDraftRow->getName() == "First edited"
                      && switchProcessor.getMappings()[0].title == "First",
                  "Editing an existing mapping must preview its title without committing it");
            switchTitle->setText({}, false);
            if (switchTitle->onTextChange) switchTitle->onTextChange();
            switchProcessor.toggleLearnedNote(61);
            const auto firstNoteLabel = "(C4 | C#4) "
                + juce::String::charToString(static_cast<juce::juce_wchar>(0x25b6)) + " E4";
            for (int attempt = 0; attempt < 20; ++attempt)
            {
                auto* component = switchList->getComponentForRowNumber(0);
                if (component != nullptr && component->getName() == firstNoteLabel)
                    break;
                juce::Thread::sleep(50);
                juce::Timer::callPendingTimersSynchronously();
            }
            firstDraftRow = switchList->getComponentForRowNumber(0);
            check(firstDraftRow != nullptr && firstDraftRow->getName() == firstNoteLabel
                      && ! switchProcessor.getMappings()[0].inputNotes[61],
                  "Editing notes must update the existing row without committing them");
            switchTitle->setText("First edited", false);
            if (switchTitle->onTextChange) switchTitle->onTextChange();
            clickRow(0, true);
            check(switchTitle->getText() == "First edited" && switchProcessor.getMappings()[0].title == "First",
                  "Double-clicking the current mapping must leave its draft unchanged");
            check(switchStatus->getText().isEmpty(),
                  "Double-clicking the current mapping must not show a save confirmation");
            clickRow(1, false);
            check(switchList->getSelectedRow() == 0 && switchTitle->getText() == "First edited",
                  "A single click must not switch the mapping being edited");
            clickRow(1, true);
            auto saved = switchProcessor.getMappings();
            check(saved[0].title == "First edited" && saved[0].inputNotes[61]
                      && switchTitle->getText() == "Second" && switchList->getSelectedRow() == 1
                      && switchProcessor.getSelectedNotes(false)[62],
                  "Double-clicking another mapping must save the draft and load the selected mapping");
            check(switchStatus->getText() == "Mapping saved",
                  "Automatically saving a mapping must show a confirmation");
            check(switchStatus->findColour(juce::Label::textColourId) != EditorColours::text,
                  "Save confirmation text must use a subtler colour than primary text");
            juce::Thread::sleep(3200);
            juce::Timer::callPendingTimersSynchronously();
            check(switchStatus->getText().isEmpty(), "The save confirmation must disappear after a few seconds");
            switchTitle->setText("Second draft");
            if (switchTitle->onTextChange) switchTitle->onTextChange();
            auto* secondDraftRow = switchList->getComponentForRowNumber(1);
            check(secondDraftRow != nullptr && secondDraftRow->getName() == "Second draft",
                  "The newly opened mapping must show its live draft");
            switchCancel->onClick();
            check(switchProcessor.getMappings()[1].title == "Second",
                  "Cancel after switching must discard only the new draft");
            auto* cancelledRow = switchList->getComponentForRowNumber(1);
            check(cancelledRow != nullptr && cancelledRow->getName() == "Second",
                  "Cancelling an existing draft must restore its original list label");
            switchAdd->onClick();
            check(switchList->getListBoxModel()->getNumRows() == 3 && switchList->getSelectedRow() == 2,
                  "A new draft must appear after existing mappings");
            switchTitle->setText("New draft");
            clickRow(0, true);
            saved = switchProcessor.getMappings();
            check(saved.size() == 3 && saved[2].title == "New draft"
                      && switchTitle->getText() == "First edited" && switchList->getSelectedRow() == 0,
                  "Switching from a new draft must save it before opening the selected mapping");
            check(switchStatus->getText() == "Mapping saved",
                  "Saving a new draft while switching must show a confirmation");
            switchTitle->setText("Stale draft");
            auto replacement = switchProcessor.getMappings();
            replacement[0].title = "Restored";
            switchProcessor.setMappings(replacement);
            clickRow(1, true);
            check(switchProcessor.getMappings()[0].title == "Restored" && ! switchTitle->isVisible(),
                  "A stale draft must not overwrite restored mappings or open another mapping");
            check(switchStatus->getText() == "Mappings changed; draft discarded.",
                  "An error must replace the save confirmation");
            check(switchStatus->findColour(juce::Label::textColourId) != EditorColours::statusText,
                  "Errors must remain visually distinct from save confirmations");
            juce::Thread::sleep(3200);
            juce::Timer::callPendingTimersSynchronously();
            check(switchStatus->getText() == "Mappings changed; draft discarded.",
                  "Errors must remain visible after the save confirmation would expire");
        }
    }

    {
        auto scrollingProcessorStorage = std::make_unique<MidiMapperProcessor>();
        auto& scrollingProcessor = *scrollingProcessorStorage;
        std::vector<NoteMapping> manyMappings(30);
        manyMappings.front().title = "First mapping";
        scrollingProcessor.setMappings(manyMappings);
        MidiMapperEditor scrollingEditor(scrollingProcessor);
        juce::ListBox* scrollingList = nullptr;
        juce::TextEditor* scrollingTitle = nullptr;
        juce::Button* scrollingAdd = nullptr;
        for (auto* child : scrollingEditor.getChildren())
        {
            if (auto* candidate = dynamic_cast<juce::ListBox*>(child)) scrollingList = candidate;
            if (auto* candidate = dynamic_cast<juce::TextEditor*>(child))
                if (candidate->getName() == "Title") scrollingTitle = candidate;
            if (auto* candidate = dynamic_cast<juce::Button*>(child))
                if (candidate->getButtonText() == "Add") scrollingAdd = candidate;
        }
        check(scrollingList != nullptr && scrollingTitle != nullptr && scrollingAdd != nullptr,
              "Scrolling draft tests require the list and editing controls");
        if (scrollingList != nullptr && scrollingTitle != nullptr && scrollingAdd != nullptr)
        {
            scrollingAdd->onClick();
            scrollingTitle->setText("Last draft");
            scrollingList->getViewport()->setViewPosition(0, 0);
            auto* content = scrollingList->getComponentForRowNumber(0);
            auto* target = content != nullptr ? content->getParentComponent() : nullptr;
            check(target != nullptr, "The first mapping must be visible after scrolling up");
            if (target != nullptr)
            {
                const juce::Point<float> position(10.0f, 10.0f);
                const auto time = juce::Time::getCurrentTime();
                const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(), position,
                                             juce::ModifierKeys::leftButtonModifier, 1.0f,
                                             0.0f, 0.0f, 0.0f, 0.0f, target, target, time, position, time, 2, false);
                target->mouseDown(event);
                target->mouseUp(event);
                check(scrollingList->getViewport()->getViewPositionY() == 0,
                      "Clicking another row must not scroll away from it while editing a draft");
                target->mouseDoubleClick(event);
                check(scrollingProcessor.getMappings().size() == 31
                          && scrollingProcessor.getMappings().back().title == "Last draft"
                          && scrollingTitle->getText() == "First mapping" && scrollingList->getSelectedRow() == 0,
                      "Double-clicking a scrolled row must save the draft and open that mapping");
            }
        }
    }

    {
        MidiMapperProcessor heldProcessor;
        heldProcessor.prepareToPlay(44100.0, 128);
        MidiMapperEditor heldEditor(heldProcessor);
        juce::Button* add = nullptr;
        juce::Button* cancel = nullptr;
        juce::ListBox* heldList = nullptr;
        for (auto* child : heldEditor.getChildren())
        {
            if (auto* button = dynamic_cast<juce::Button*>(child))
            {
                if (button->getButtonText() == "Add") add = button;
                if (button->getButtonText() == "Cancel") cancel = button;
            }
            if (auto* listComponent = dynamic_cast<juce::ListBox*>(child))
                heldList = listComponent;
        }
        check(add != nullptr && cancel != nullptr && heldList != nullptr, "The editor must provide Add, Cancel and a list");
        if (add != nullptr && cancel != nullptr && heldList != nullptr)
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
            const auto triangle = juce::String::charToString(static_cast<juce::juce_wchar>(0x25b6));
            auto* heldRow = heldList->getComponentForRowNumber(0);
            check(heldRow != nullptr && heldRow->getName() == "(C4 | E4) " + triangle + " (C4 | E4)",
                  "The new draft row must immediately show the held notes");
            cancel->onClick();
            check(heldList->getListBoxModel()->getNumRows() == 0,
                  "Cancelling a held-note draft must remove its row");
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
        previewProcessor.setInputMonitorEnabled(false);
        previewProcessor.prepareToPlay(44100.0, 128);
        NoteMapping first;
        first.inputNotes[48] = true;
        first.ignoreInputOctave = true;
        first.outputNotes[60] = true;
        first.outputNotes[61] = true;
        NoteMapping second;
        second.inputNotes[49] = true;
        second.outputNotes[62] = true;
        previewProcessor.setMappings({ first, second });
        MidiMapperEditor previewEditor(previewProcessor);
        juce::MidiKeyboardComponent* inputKeyboard = nullptr;
        juce::MidiKeyboardComponent* outputKeyboard = nullptr;
        juce::ListBox* previewList = nullptr;
        juce::Button* previewCancel = nullptr;
        for (auto* child : previewEditor.getChildren())
        {
            if (auto* candidate = dynamic_cast<juce::MidiKeyboardComponent*>(child))
            {
                if (candidate->getName() == "Output keyboard")
                    outputKeyboard = candidate;
                else if (candidate->getName() == "Input keyboard")
                    inputKeyboard = candidate;
            }
            if (auto* candidate = dynamic_cast<juce::ListBox*>(child))
                previewList = candidate;
            if (auto* candidate = dynamic_cast<juce::Button*>(child))
                if (candidate->getButtonText() == "Cancel")
                    previewCancel = candidate;
        }
        check(inputKeyboard != nullptr && outputKeyboard != nullptr && outputKeyboard->isVisible() && previewList != nullptr
                  && previewList->getSelectedRow() == 0 && previewCancel != nullptr,
              "The output keyboard must remain visible outside edit mode");
        if (inputKeyboard != nullptr && outputKeyboard != nullptr && previewList != nullptr && previewCancel != nullptr)
        {
            const auto markerColour = [&previewEditor](juce::MidiKeyboardComponent& keyboard, int note,
                                                       int dx = 0, int y = -6)
            {
                const auto key = keyboard.getRectangleForKey(note);
                const auto image = previewEditor.createComponentSnapshot(previewEditor.getLocalBounds());
                return image.getPixelAt(juce::roundToInt(static_cast<float>(keyboard.getX()) + key.getCentreX()) + dx,
                                        keyboard.getY() + y);
            };
            const auto keyTopColour = [](juce::MidiKeyboardComponent& keyboard, int note)
            {
                const auto key = keyboard.getRectangleForKey(note);
                const auto image = keyboard.createComponentSnapshot(keyboard.getLocalBounds());
                const auto x = juce::MidiMessage::isMidiNoteBlack(note) ? key.getCentreX()
                    : key.getX() + key.getWidth() * 0.25f;
                return image.getPixelAt(juce::roundToInt(x), juce::roundToInt(key.getY() + 4.0f));
            };
            const auto firstInputMarker = markerColour(*inputKeyboard, 48);
            const auto octaveInputMarker = markerColour(*inputKeyboard, 60);
            const auto firstOutputMarker = markerColour(*outputKeyboard, 60);
            const auto blackOutputMarker = markerColour(*outputKeyboard, 61);
            const auto inputKeyTop = keyTopColour(*inputKeyboard, 48);
            const auto outputKeyTop = keyTopColour(*outputKeyboard, 61);
            const auto circleCorner = markerColour(*outputKeyboard, 60, -3, -8);
            previewList->deselectAllRows();
            const auto idleInput = markerColour(*inputKeyboard, 48);
            const auto idleOctave = markerColour(*inputKeyboard, 60);
            const auto idleInputBlack = markerColour(*inputKeyboard, 49);
            const auto idleOutput = markerColour(*outputKeyboard, 60);
            const auto idleOutputBlack = markerColour(*outputKeyboard, 61);
            const auto idleSecondOutput = markerColour(*outputKeyboard, 62);
            check(firstInputMarker == EditorColours::inputKeyPreview
                      && firstOutputMarker == EditorColours::outputKeyPreview,
                  "Mapping preview circles must use the configured colours");
            check(inputKeyTop == keyTopColour(*inputKeyboard, 48)
                      && outputKeyTop == keyTopColour(*outputKeyboard, 61),
                  "Mapping preview circles must not cover the keys");
            check(circleCorner == markerColour(*outputKeyboard, 60, -3, -8),
                  "Mapping preview markers must be circular rather than rectangular");
            check(firstInputMarker != idleInput && octaveInputMarker != idleOctave
                      && firstOutputMarker != idleOutput && blackOutputMarker != idleOutputBlack,
                  "A selected mapping must preview both sides, including black keys and matching octaves");
            previewList->selectRow(1);
            check(markerColour(*inputKeyboard, 48) == idleInput
                      && markerColour(*inputKeyboard, 49) != idleInputBlack
                      && markerColour(*outputKeyboard, 60) == idleOutput
                      && markerColour(*outputKeyboard, 62) != idleSecondOutput,
                  "Preview markers must follow the selected mapping");
            previewList->selectRow(0);
            const auto initialLowest = inputKeyboard->getLowestVisibleKey();
            const auto initialPosition = inputKeyboard->getRectangleForKey(48).getCentreX();
            inputKeyboard->setLowestVisibleKey(24);
            inputKeyboard->dispatchPendingMessages();
            outputKeyboard->dispatchPendingMessages();
            check(inputKeyboard->getRectangleForKey(48).getCentreX() != initialPosition
                      && markerColour(*inputKeyboard, 48) == firstInputMarker
                      && markerColour(*outputKeyboard, 60) == firstOutputMarker,
                  "Preview circles must stay aligned with both keyboards when scrolling");
            inputKeyboard->setLowestVisibleKey(initialLowest);
            inputKeyboard->dispatchPendingMessages();
            outputKeyboard->dispatchPendingMessages();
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
            check(markerColour(*outputKeyboard, 60) == firstOutputMarker,
                  "The mapping preview must remain visible while its output note is playing");
            const auto blackKeyColour = keyColour(61);
            check(selectedColour.getRed() > 240 && selectedColour.getGreen() > 200 && selectedColour.getBlue() < 130
                      && blackKeyColour == selectedColour,
                  "Active white and black output keys must appear bright yellow");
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
                check(markerColour(*outputKeyboard, 62) == idleSecondOutput,
                      "Editing must hide the saved mapping preview while showing the draft");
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
                check(markerColour(*outputKeyboard, 62) != idleSecondOutput,
                      "Exiting edit mode must restore the selected mapping preview");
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
            const auto previewUpdated = [&]
            {
                return markerColour(*inputKeyboard, 48) == idleInput
                    && markerColour(*outputKeyboard, 60) == idleOutput
                    && markerColour(*outputKeyboard, 62) != idleSecondOutput;
            };
            for (int attempt = 0; attempt < 10 && ! previewUpdated(); ++attempt)
                tick();
            check(previewList->getSelectedRow() == 0,
                  "A pending match from an old mapping order must not select a different row");
            check(previewUpdated(),
                  "Mapping changes must refresh the preview even when the selected row stays the same");
        }
    }
    {
        MidiMapperProcessor closingProcessor;
        closingProcessor.setInputMonitorEnabled(false);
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
        auto latchedProcessor = std::make_unique<MidiMapperProcessor>();
        auto& latched = *latchedProcessor;
        latched.setInputMonitorEnabled(false);
        juce::AudioBuffer<float> audioBuffer(0, 128);
        latched.prepareToPlay(44100.0, 128);
        NoteMapping first;
        first.inputNotes[60] = true;
        first.outputNotes[64] = true;
        NoteMapping second;
        second.inputNotes[61] = true;
        second.outputNotes[65] = true;
        latched.setMappings({ first, second });
        const auto render = [&](std::initializer_list<juce::MidiMessage> messages)
        {
            juce::MidiBuffer buffer;
            for (const auto& message : messages)
                buffer.addEvent(message, 17);
            latched.processBlock(audioBuffer, buffer);
            std::vector<juce::MidiMessage> result;
            for (const auto event : buffer)
                result.push_back(event.getMessage());
            return result;
        };
        render({});
        check(! latched.isLatchEnabled(), "Latch must default to off");
        MidiMapperEditor latchEditor(latched);
        juce::Button* latchButton = nullptr;
        juce::Button* immediateAdd = nullptr;
        juce::Button* immediateCancel = nullptr;
        juce::Label* latchStatus = nullptr;
        for (auto* child : latchEditor.getChildren())
        {
            if (auto* button = dynamic_cast<juce::Button*>(child))
            {
                if (button->getButtonText() == "Latch")
                    latchButton = button;
                else if (button->getButtonText() == "Add")
                    immediateAdd = button;
                else if (button->getButtonText() == "Cancel")
                    immediateCancel = button;
            }
            if (auto* label = dynamic_cast<juce::Label*>(child))
                if (label->getName() == "Status") latchStatus = label;
        }
        check(latchButton != nullptr && ! latchButton->getToggleState(), "The editor must expose the latch setting");
        if (latchButton != nullptr)
            latchButton->setToggleState(true, juce::sendNotificationSync);
        check(latched.isLatchEnabled(), "The latch control must update the processor");
        check(latchStatus != nullptr && latchStatus->getText() == "Latch enabled",
              "Enabling latch must show a confirmation");
        if (immediateAdd != nullptr && immediateCancel != nullptr && latchButton != nullptr)
        {
            immediateAdd->onClick();
            check(! latchButton->isEnabled(), "Editing must be available immediately after changing latch");
            immediateCancel->onClick();
        }
        check(render({}).size() == 16, "Changing latch mode must silence existing notes");
        auto events = render({ juce::MidiMessage::noteOn(2, 60, static_cast<juce::uint8>(90)) });
        check(events.size() == 1 && events[0].isNoteOn() && events[0].getNoteNumber() == 64,
              "Latch must start the mapped chord");
        check(render({ juce::MidiMessage::noteOff(2, 60) }).empty()
                  && latched.getDisplayedNoteChannels(60) == 2 && latched.getOutputNoteChannels(64) == 2,
              "Releasing a latched input must keep its input and chord displayed");
        events = render({ juce::MidiMessage::noteOn(2, 61, static_cast<juce::uint8>(70)) });
        check(events.size() == 2 && events[0].isNoteOff() && events[0].getNoteNumber() == 64
                  && events[1].isNoteOn() && events[1].getNoteNumber() == 65 && events[1].getVelocity() == 70,
              "A different input must release the old chord before starting the new one");
        check(render({ juce::MidiMessage::noteOff(2, 60), juce::MidiMessage::noteOff(2, 61) }).empty()
                  && latched.getDisplayedNoteChannels(60) == 0 && latched.getOutputNoteChannels(65) == 2,
              "Note-offs must not release a replacement latch");
        events = render({ juce::MidiMessage::noteOn(2, 61, static_cast<juce::uint8>(80)) });
        check(events.size() == 1 && events[0].isNoteOff() && events[0].getNoteNumber() == 65
                  && latched.getOutputNoteChannels(65) == 0,
              "Pressing the same input again must stop the latch");
        render({ juce::MidiMessage::noteOff(2, 61) });
        render({ juce::MidiMessage::noteOn(2, 60, static_cast<juce::uint8>(90)) });
        events = render({ juce::MidiMessage::noteOn(2, 62, static_cast<juce::uint8>(90)) });
        check(events.size() == 1 && events[0].isNoteOff() && events[0].getNoteNumber() == 64,
              "An unmatched input must stop the previous chord");
        render({ juce::MidiMessage::noteOff(2, 60), juce::MidiMessage::noteOff(2, 62) });
        events = render({ juce::MidiMessage::noteOn(3, 60, static_cast<juce::uint8>(90)) });
        check(events.size() == 1 && events[0].isNoteOn() && events[0].getChannel() == 3,
              "An input after an unmatched note must start its mapping");
        events = render({ juce::MidiMessage::noteOn(4, 60, static_cast<juce::uint8>(90)) });
        check(events.size() == 2 && events[0].isNoteOff() && events[0].getChannel() == 3
                  && events[1].isNoteOn() && events[1].getChannel() == 4,
              "The same pitch on another channel must replace the latch");
        events = render({ juce::MidiMessage::allNotesOff(4) });
        check(latched.getOutputNoteChannels(64) == 0 && latched.getDisplayedNoteChannels(60) == 4,
              "All-notes-off must release the latch on its channel without clearing other held channels");
        render({ juce::MidiMessage::noteOff(3, 60) });
        render({ juce::MidiMessage::noteOn(2, 60, static_cast<juce::uint8>(90)) });
        latched.setLatchEnabled(false);
        check(render({}).size() == 16 && latched.getOutputNoteChannels(64) == 0,
              "Disabling latch must silence a latched chord");
        events = render({ juce::MidiMessage::noteOn(2, 61, static_cast<juce::uint8>(90)),
                          juce::MidiMessage::noteOff(2, 61) });
        check(events.size() == 2 && events[0].isNoteOn() && events[1].isNoteOff(),
              "Disabling latch must restore ordinary note-off behavior");
        latched.setLatchEnabled(true);
        render({});
        juce::MidiBuffer timed;
        timed.addEvent(juce::MidiMessage::noteOn(2, 60, static_cast<juce::uint8>(90)), 10);
        timed.addEvent(juce::MidiMessage::noteOff(2, 60), 30);
        timed.addEvent(juce::MidiMessage::noteOn(2, 61, static_cast<juce::uint8>(70)), 50);
        timed.addEvent(juce::MidiMessage::noteOff(2, 61), 70);
        latched.processBlock(audioBuffer, timed);
        auto event = timed.begin();
        bool correctTiming = timed.getNumEvents() == 3;
        if (correctTiming)
        {
            correctTiming = (*event).samplePosition == 10 && (*event).getMessage().isNoteOn();
            ++event;
            correctTiming = correctTiming && (*event).samplePosition == 50 && (*event).getMessage().isNoteOff();
            ++event;
            correctTiming = correctTiming && (*event).samplePosition == 50 && (*event).getMessage().isNoteOn();
        }
        check(correctTiming, "Latch transitions must retain their MIDI sample positions within a block");
        juce::MemoryBlock state;
        latched.getStateInformation(state);
        auto restored = std::make_unique<MidiMapperProcessor>();
        restored->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        check(restored->isLatchEnabled() && restored->getMappings().size() == 2,
              "JSON project state must restore both latch mode and mappings");
        const char invalidLatch[] = "{\"version\":1,\"latchEnabled\":1,\"maps\":[]}";
        restored->setStateInformation(invalidLatch, static_cast<int>(sizeof(invalidLatch) - 1));
        check(restored->isLatchEnabled() && restored->getMappings().size() == 2,
              "Invalid latch settings must not replace the previous state");
        const char legacy[] = "{\"version\":1,\"maps\":[]}";
        restored->setStateInformation(legacy, static_cast<int>(sizeof(legacy) - 1));
        check(! restored->isLatchEnabled() && restored->getMappings().empty(),
              "Older JSON state must load with latch disabled");
        MidiMapperEditor editEditor(latched);
        juce::Button* add = nullptr;
        juce::Button* cancel = nullptr;
        latchButton = nullptr;
        for (auto* child : editEditor.getChildren())
            if (auto* button = dynamic_cast<juce::Button*>(child))
            {
                if (button->getButtonText() == "Latch")
                    latchButton = button;
                else if (button->getButtonText() == "Add")
                    add = button;
                else if (button->getButtonText() == "Cancel")
                    cancel = button;
            }
        if (add != nullptr && cancel != nullptr && latchButton != nullptr)
        {
            add->onClick();
            check(! latchButton->isEnabled(), "Latch must not change while editing a mapping");
            events = render({ juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(90)),
                              juce::MidiMessage::noteOff(1, 60) });
            check(events.size() == 18 && events[16].isNoteOn() && events[17].isNoteOff(),
                  "Latch must not alter edit-mode passthrough");
            cancel->onClick();
            check(latchButton->isEnabled(), "Latch must be available again after editing");
        }
        else
            check(false, "The editor must expose Add, Cancel, and Latch controls");
    }
    {
        NoteMapping mapping;
        mapping.inputNotes[43] = true;
        for (const int note : {55, 59, 62, 65})
            mapping.outputNotes[static_cast<std::size_t>(note)] = true;
        const auto triangle = juce::String::charToString(static_cast<juce::juce_wchar>(0x25b6));
        auto labelProcessor = std::make_unique<MidiMapperProcessor>();
        labelProcessor->setMappings({ mapping });
        auto labelEditor = std::make_unique<MidiMapperEditor>(*labelProcessor);
        juce::ListBox* labelList = nullptr;
        for (auto* child : labelEditor->getChildren())
            if (auto* candidate = dynamic_cast<juce::ListBox*>(child))
                labelList = candidate;
        auto* row = labelList != nullptr ? labelList->getComponentForRowNumber(0) : nullptr;
        check(row != nullptr && row->getName() == "G2 " + triangle + " G7",
              "The mapping table row must expose its generated label");
    }
}
