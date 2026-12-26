#include "MidiTestSupport.h"
#include "../Source/MonitorSettings.h"
#include <algorithm>
#include <memory>

void runPluginProcessorTests(TestContext& check)
{
    {
        MidiMapperProcessor instrument;
        check(instrument.isInputMonitorEnabled(), "New instances must default to input monitoring");
        instrument.prepareToPlay(44100.0, 128);
        juce::AudioBuffer<float> initialAudio(2, 128);
        juce::MidiBuffer initialMidi;
        initialMidi.addEvent(juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(90)), 17);
        instrument.processBlock(initialAudio, initialMidi);
        check(initialMidi.getNumEvents() == 1 && (*initialMidi.begin()).samplePosition == 17
                  && (*initialMidi.begin()).getMessage().getNoteNumber() == 60
                  && initialAudio.getMagnitude(0, 17, 111) > 0.0f,
              "A new instance without mappings must play and output its input notes");
        instrument.setInputMonitorEnabled(false);
        check(instrument.acceptsMidi() && instrument.producesMidi() && ! instrument.isMidiEffect(),
              "The instrument must accept and output MIDI without identifying as a MIDI effect");
        check(instrument.getTotalNumInputChannels() == 0 && instrument.getTotalNumOutputChannels() == 2,
              "The instrument must expose a stereo output and no audio input");

        instrument.setSound(SoundPreset::none);
        instrument.prepareToPlay(44100.0, 128);
        NoteMapping mapping;
        mapping.inputNotes[60] = true;
        mapping.outputNotes[64] = true;
        instrument.setMappings({ mapping });
        juce::AudioBuffer<float> audio(2, 128);
        juce::MidiBuffer midi;
        instrument.processBlock(audio, midi);
        for (int channel = 0; channel < audio.getNumChannels(); ++channel)
            for (int sample = 0; sample < audio.getNumSamples(); ++sample)
                audio.setSample(channel, sample, 0.5f);
        midi.clear();
        midi.addEvent(juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(90)), 17);
        instrument.processBlock(audio, midi);
        check(midi.getNumEvents() == 1 && (*midi.begin()).samplePosition == 17
                  && (*midi.begin()).getMessage().isNoteOn()
                  && (*midi.begin()).getMessage().getNoteNumber() == 64,
              "The instrument must emit mapped MIDI at the original sample position");
        check(audio.getMagnitude(0, 0, 128) == 0.0f && audio.getMagnitude(1, 0, 128) == 0.0f,
              "The instrument must output silence on both audio channels");
    }

    {
        auto monitored = std::make_unique<MidiMapperProcessor>();
        monitored->setInputMonitorEnabled(false);
        monitored->prepareToPlay(1000.0, 128);
        NoteMapping mapping;
        mapping.inputChannel = 2;
        mapping.inputNotes[60] = true;
        mapping.outputNotes[64] = true;
        monitored->setMappings({ mapping });
        monitored->setMonitorEnabled(true);
        juce::AudioBuffer<float> audio(0, 128);
        const auto render = [&](std::initializer_list<juce::MidiMessage> input = {})
        {
            juce::MidiBuffer buffer;
            for (const auto& message : input)
                buffer.addEvent(message, 17);
            monitored->processBlock(audio, buffer);
            std::vector<std::pair<int, juce::MidiMessage>> events;
            for (const auto event : buffer)
                events.emplace_back(event.samplePosition, event.getMessage());
            return events;
        };
        render();
        monitored->requestMonitor(0, monitored->getMappingsRevision());
        auto events = render();
        check(events.size() == 1 && events[0].first == 0 && events[0].second.isNoteOn()
                  && events[0].second.getChannel() == 2 && events[0].second.getNoteNumber() == 64,
              "Manual monitoring must play the chord on the input channel when output follows input");
        const auto fullBlocks = MonitorSettings::durationMs / 128;
        for (int block = 1; block < fullBlocks; ++block)
            render();
        events = render();
        check(events.size() == 1 && events[0].first == MonitorSettings::durationMs - fullBlocks * 128
                  && events[0].second.isNoteOff() && events[0].second.getNoteNumber() == 64,
              "An audition must release at the configured sample-accurate duration");

        monitored->requestMonitor(0, monitored->getMappingsRevision());
        render();
        check(render({ juce::MidiMessage::noteOn(2, 60, static_cast<juce::uint8>(90)) }).empty(),
              "A held input must share auditioned output notes");
        for (int elapsed = 2 * 128; elapsed <= MonitorSettings::durationMs; elapsed += 128)
            check(render().empty(), "Audition expiry must not release output held by an input");
        events = render({ juce::MidiMessage::noteOff(2, 60) });
        check(events.size() == 1 && events[0].second.isNoteOff(),
              "The final input release must stop a shared auditioned note");

        monitored->requestMonitor(0, monitored->getMappingsRevision());
        render();
        monitored->setMonitorEnabled(false);
        events = render();
        check(events.size() == 1 && events[0].second.isNoteOff(),
              "Disabling monitoring must stop the current audition without a panic");
        monitored->setMonitorEnabled(true);
        const auto staleRevision = monitored->getMappingsRevision();
        monitored->requestMonitor(0, staleRevision);
        monitored->setMappings({ mapping });
        events = render();
        check(std::none_of(events.begin(), events.end(), [](const auto& event) { return event.second.isNoteOn(); }),
              "A request for an obsolete mapping revision must not play");

        NoteMapping other = mapping;
        other.outputChannel = 5;
        other.outputNotes.fill(false);
        other.outputNotes[70] = true;
        monitored->setMappings({ mapping, other });
        render();
        monitored->requestMonitor(0, monitored->getMappingsRevision());
        render();
        monitored->requestMonitor(1, monitored->getMappingsRevision());
        juce::AudioBuffer<float> emptyAudio(0, 0);
        juce::MidiBuffer emptyMidi;
        monitored->processBlock(emptyAudio, emptyMidi);
        check(emptyMidi.isEmpty(), "A zero-length block must not consume an audition request");
        events = render();
        check(events.size() == 2 && events[0].second.isNoteOff() && events[0].second.getNoteNumber() == 64
                  && events[1].second.isNoteOn() && events[1].second.getChannel() == 5
                  && events[1].second.getNoteNumber() == 70,
              "A new audition must replace the old chord using its explicit output channel");
        events = render({ juce::MidiMessage::allSoundOff(5) });
        check(events.size() == 2 && events[0].second.isNoteOff() && events[1].second.isAllSoundOff()
                  && render().empty(),
              "All-sound-off on the audition channel must stop the audition");
        monitored->requestMonitor(1, monitored->getMappingsRevision());
        render();
        monitored->setMappings({ mapping });
        events = render();
        check(events.size() == 16 && render().empty(),
              "A mapping change must panic and clear any pending audition release");

        monitored->setEditorSize(1200, 700);
        juce::MemoryBlock state;
        monitored->getStateInformation(state);
        auto restored = std::make_unique<MidiMapperProcessor>();
        restored->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        check(restored->isMonitorEnabled() && restored->getEditorSize() == std::make_pair(1200, 700),
              "Monitor and editor size must round-trip with the project state");
        const char invalid[] = "{\"version\":1,\"maps\":[],\"monitorEnabled\":1}";
        restored->setStateInformation(invalid, static_cast<int>(sizeof(invalid) - 1));
        check(restored->isMonitorEnabled() && restored->getEditorSize() == std::make_pair(1200, 700),
              "Invalid monitor state must not replace the previous state");
        const char invalidWindow[] = "{\"version\":1,\"maps\":[],\"window\":{\"width\":-1,\"height\":700}}";
        restored->setStateInformation(invalidWindow, static_cast<int>(sizeof(invalidWindow) - 1));
        check(restored->isMonitorEnabled() && restored->getEditorSize() == std::make_pair(1200, 700),
              "Invalid window dimensions must not replace the previous state");
        const char legacy[] = "{\"version\":1,\"maps\":[]}";
        restored->setStateInformation(legacy, static_cast<int>(sizeof(legacy) - 1));
        check(! restored->isMonitorEnabled() && restored->getEditorSize() == std::make_pair(0, 0),
              "Older state must default to monitoring off and no saved size");
    }

    {
        auto bypass = std::make_unique<MidiMapperProcessor>();
        bypass->prepareToPlay(48000.0, 512);
        NoteMapping mapping;
        mapping.inputNotes[60] = true;
        mapping.outputNotes[64] = true;
        bypass->setMappings({ mapping });
        bypass->setLatchEnabled(true);
        juce::AudioBuffer<float> audio(2, 512);
        const auto render = [&](std::initializer_list<std::pair<juce::MidiMessage, int>> input = {})
        {
            juce::MidiBuffer buffer;
            for (const auto& event : input)
                buffer.addEvent(event.first, event.second);
            bypass->processBlock(audio, buffer);
            std::vector<std::pair<int, juce::MidiMessage>> events;
            for (const auto event : buffer)
                events.emplace_back(event.samplePosition, event.getMessage());
            return events;
        };
        render();
        auto events = render({ { juce::MidiMessage::noteOn(2, 60, static_cast<juce::uint8>(90)), 17 } });
        check(events.size() == 1 && events[0].second.getNoteNumber() == 60,
              "Input monitoring must bypass mappings by default for new instances");
        bypass->setInputMonitorEnabled(false);
        render();
        events = render({ { juce::MidiMessage::noteOn(2, 60, static_cast<juce::uint8>(90)), 17 } });
        check(events.size() == 1 && events[0].second.getNoteNumber() == 64,
              "Mapped notes must play normally before input monitoring is enabled");
        bypass->setInputMonitorEnabled(true);
        events = render({ { juce::MidiMessage::noteOn(2, 60, static_cast<juce::uint8>(92)), 17 } });
        check(events.size() == 17 && events.back().first == 17 && events.back().second.isNoteOn()
                  && events.back().second.getNoteNumber() == 60,
              "Input monitoring must bypass even a matching mapping");
        render({ { juce::MidiMessage::noteOff(2, 60), 17 } });
        events = render({ { juce::MidiMessage::noteOn(2, 62, static_cast<juce::uint8>(91)), 17 } });
        check(events.size() == 1 && events.back().first == 17 && events.back().second.isNoteOn()
                  && events.back().second.getChannel() == 2 && events.back().second.getNoteNumber() == 62
                  && events.back().second.getVelocity() == 91 && audio.getMagnitude(0, 17, 495) > 0.0f
                  && bypass->getOutputNoteChannels(64) == 0 && bypass->getOutputNoteChannels(62) == 2,
              "Input monitoring must stop mapped notes and play unmatched input with its original channel and velocity");
        bypass->setInputMonitorEnabled(true);
        check(render().empty(), "Re-selecting input monitoring must not interrupt held notes");
        events = render({ { juce::MidiMessage::noteOff(2, 62), 37 } });
        check(events.size() == 1 && events[0].first == 37 && events[0].second.isNoteOff()
                  && events[0].second.getNoteNumber() == 62 && bypass->getOutputNoteChannels(62) == 0,
              "Input monitoring must pass note releases through even when Latch is enabled");
        events = render({ { juce::MidiMessage::controllerEvent(2, 1, 100), 23 } });
        check(events.size() == 1 && events[0].first == 23 && events[0].second.isController()
                  && events[0].second.getControllerNumber() == 1 && events[0].second.getControllerValue() == 100,
              "Input monitoring must preserve controller messages and timing");
        render({ { juce::MidiMessage::noteOn(2, 62, static_cast<juce::uint8>(91)), 17 } });
        bypass->setInputMonitorEnabled(false);
        check(render().size() == 16 && bypass->getOutputNoteChannels(62) == 0,
              "Leaving input monitoring must stop any passed-through notes");
        events = render({ { juce::MidiMessage::noteOn(2, 60, static_cast<juce::uint8>(90)), 17 } });
        check(events.size() == 1 && events[0].second.getNoteNumber() == 64,
              "Disabling input monitoring must restore mapped routing");

        bypass->setInputMonitorEnabled(true);
        bypass->setMonitorEnabled(true);
        juce::MemoryBlock state;
        bypass->getStateInformation(state);
        auto restored = std::make_unique<MidiMapperProcessor>();
        restored->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        check(restored->isInputMonitorEnabled() && restored->isMonitorEnabled(),
              "Both monitor settings must be saved independently");
        const char invalid[] = "{\"version\":1,\"maps\":[],\"inputMonitorEnabled\":1}";
        restored->setStateInformation(invalid, static_cast<int>(sizeof(invalid) - 1));
        check(restored->isInputMonitorEnabled() && restored->getMappings().size() == 1,
              "Invalid input monitor state must not replace the project");
        const char legacy[] = "{\"version\":1,\"maps\":[],\"monitorEnabled\":true}";
        restored->setStateInformation(legacy, static_cast<int>(sizeof(legacy) - 1));
        check(restored->isInputMonitorEnabled() && restored->isMonitorEnabled(),
              "Older empty projects must retain mapping monitoring and enable input monitoring by default");
        const char explicitOff[] = "{\"version\":1,\"maps\":[],\"inputMonitorEnabled\":false}";
        restored->setStateInformation(explicitOff, static_cast<int>(sizeof(explicitOff) - 1));
        check(! restored->isInputMonitorEnabled(), "A saved input monitor choice must override the empty default");
        restored->setMappings({ mapping });
        restored->setMappings({});
        check(! restored->isInputMonitorEnabled(),
              "Adding or removing mappings must not override the input monitor choice");
    }

    {
        auto shared = std::make_unique<MidiMapperProcessor>();
        shared->prepareToPlay(48000.0, 512);
        NoteMapping mapping;
        mapping.inputNotes[60] = true;
        mapping.outputNotes[64] = true;
        shared->setMappings({ mapping });
        shared->setInputMonitorEnabled(true);
        shared->setMonitorEnabled(true);
        juce::AudioBuffer<float> audio(2, 512);
        const auto render = [&](std::initializer_list<juce::MidiMessage> input = {})
        {
            juce::MidiBuffer buffer;
            for (const auto& message : input)
                buffer.addEvent(message, 17);
            shared->processBlock(audio, buffer);
            std::vector<juce::MidiMessage> events;
            for (const auto event : buffer)
                events.push_back(event.getMessage());
            return events;
        };
        render();
        auto events = render({ juce::MidiMessage::noteOn(1, 64, static_cast<juce::uint8>(90)) });
        check(events.size() == 1 && events[0].isNoteOn(), "Input monitoring must play a held note");
        shared->requestMonitor(0, shared->getMappingsRevision());
        check(render().empty(), "A mapping audition must share an already held input note");
        shared->setMonitorEnabled(false);
        check(render().empty() && shared->getOutputNoteChannels(64) != 0,
              "Ending an audition must not stop a held input note");
        events = render({ juce::MidiMessage::noteOff(1, 64) });
        check(events.size() == 1 && events[0].isNoteOff() && shared->getOutputNoteChannels(64) == 0,
              "Releasing the held input must stop the shared note");

        shared->setMonitorEnabled(true);
        shared->requestMonitor(0, shared->getMappingsRevision());
        events = render();
        check(events.size() == 1 && events[0].isNoteOn(), "A mapping audition must play during input monitoring");
        check(render({ juce::MidiMessage::noteOn(1, 64, static_cast<juce::uint8>(90)) }).empty(),
              "An input note must share an already auditioned note");
        check(render({ juce::MidiMessage::noteOff(1, 64) }).empty(),
              "Releasing input must not stop a note still being auditioned");
        shared->setMonitorEnabled(false);
        events = render();
        check(events.size() == 1 && events[0].isNoteOff() && shared->getOutputNoteChannels(64) == 0,
              "Ending the audition must release the shared note after input release");

        shared->setMonitorEnabled(true);
        render({ juce::MidiMessage::noteOn(1, 64, static_cast<juce::uint8>(90)) });
        render({ juce::MidiMessage::noteOn(1, 64, static_cast<juce::uint8>(90)) });
        shared->requestMonitor(0, shared->getMappingsRevision());
        render();
        render({ juce::MidiMessage::noteOff(1, 64) });
        render({ juce::MidiMessage::noteOff(1, 64) });
        shared->setMonitorEnabled(false);
        events = render();
        check(events.size() == 2 && events[0].isNoteOff() && events[1].isNoteOff()
                  && shared->getOutputNoteChannels(64) == 0,
              "Repeated input notes shared with an audition must all be released");

        shared->setMonitorEnabled(true);
        shared->requestMonitor(0, shared->getMappingsRevision());
        render();
        events = render({ juce::MidiMessage::noteOn(2, 64, static_cast<juce::uint8>(90)) });
        check(events.size() == 1 && events[0].isNoteOn() && events[0].getChannel() == 2,
              "An audition must not suppress the same input note on another channel");
        render({ juce::MidiMessage::noteOff(2, 64) });
        shared->setMonitorEnabled(false);
        render();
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

    {
        MidiMapperProcessor mapped;
        mapped.setInputMonitorEnabled(false);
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
        check(legacyMaps.size() == 1 && ! legacyMaps[0].ignoreInputOctave && legacyMaps[0].inputNotes[60]
                  && ! legacyProcessor.isInputMonitorEnabled(),
              "Older projects with mappings must retain mapping routing and exact octave matching");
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
}
