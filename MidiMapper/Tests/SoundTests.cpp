#include "TestSupport.h"
#include "../Source/PluginEditor.h"
#include "../Source/Sounds/Brass.h"
#include "../Source/Sounds/StringSound.h"
#include "../Source/Sounds/SweepPad.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>

void runSoundTests(TestContext& check)
{
    auto processor = std::make_unique<MidiMapperProcessor>();
    processor->setInputMonitorEnabled(false);
    processor->prepareToPlay(48000.0, 512);
    NoteMapping mapping;
    mapping.inputNotes[60] = true;
    mapping.outputNotes[64] = true;
    mapping.outputNotes[67] = true;
    processor->setMappings({ mapping });
    juce::AudioBuffer<float> audio(2, 512);
    juce::MidiBuffer midi;
    const auto render = [&](std::initializer_list<std::pair<juce::MidiMessage, int>> events = {})
    {
        midi.clear();
        for (const auto& event : events)
            midi.addEvent(event.first, event.second);
        processor->processBlock(audio, midi);
    };
    const auto on = juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100));
    const auto off = juce::MidiMessage::noteOff(1, 60);
    render();
    check(processor->getSound() == SoundPreset::piano, "New instances must default to Piano");
    processor->setSound(SoundPreset::none);
    render({ { on, 64 } });
    check(audio.getMagnitude(0, 0, 512) == 0.0f && midi.getNumEvents() == 2,
          "None must stay silent while still emitting the mapped chord");
    render({ { off, 0 } });

    std::array<std::array<float, 512>, 8> samples {};
    std::size_t soundIndex = 0;
    for (const auto preset : { SoundPreset::hollowPad, SoundPreset::piano, SoundPreset::sweepPad,
                               SoundPreset::churchOrgan, SoundPreset::rockOrgan,
                               SoundPreset::string, SoundPreset::brass, SoundPreset::electricPiano })
    {
        processor->setSound(preset);
        render({ { on, 64 } });
        check(audio.getMagnitude(0, 0, 64) == 0.0f && audio.getMagnitude(0, 64, 448) > 0.0f
                  && audio.getMagnitude(1, 64, 448) > 0.0f && midi.getNumEvents() == 2,
              "Every new sound must play mapped MIDI in stereo at the correct time");
        bool finiteAndBounded = true;
        for (int channel = 0; channel < audio.getNumChannels(); ++channel)
            for (int sample = 0; sample < audio.getNumSamples(); ++sample)
                finiteAndBounded = finiteAndBounded && std::isfinite(audio.getSample(channel, sample))
                                   && std::abs(audio.getSample(channel, sample)) <= 1.0f;
        std::copy_n(audio.getReadPointer(0), 512, samples[soundIndex++].begin());
        check(finiteAndBounded, "New sounds must produce finite audio within the output range");
        juce::MemoryBlock presetState;
        processor->getStateInformation(presetState);
        auto roundTrip = std::make_unique<MidiMapperProcessor>();
        roundTrip->setStateInformation(presetState.getData(), static_cast<int>(presetState.getSize()));
        check(roundTrip->getSound() == preset, "Every new sound must round-trip in project state");
        render({ { off, 0 } });
    }
    for (std::size_t first = 0; first < samples.size(); ++first)
        for (std::size_t second = first + 1; second < samples.size(); ++second)
        {
            float difference = 0.0f;
            for (std::size_t sample = 0; sample < samples[first].size(); ++sample)
                difference += std::abs(samples[first][sample] - samples[second][sample]);
            check(difference > 0.0001f, "New sounds must have distinct waveforms");
        }

    for (const auto preset : { SoundPreset::hollowPad, SoundPreset::sweepPad,
                               SoundPreset::string, SoundPreset::brass })
    {
        auto reference = std::make_unique<SoundEngine>();
        auto modulated = std::make_unique<SoundEngine>();
        auto otherChannel = std::make_unique<SoundEngine>();
        auto heldWheel = std::make_unique<SoundEngine>();
        auto wheelBeforeNote = std::make_unique<SoundEngine>();
        for (auto* engine : { reference.get(), modulated.get(), otherChannel.get(),
                              heldWheel.get(), wheelBeforeNote.get() })
            engine->prepare(48000.0);
        juce::AudioBuffer<float> plain(2, 512), changed(2, 512), isolated(2, 512);
        juce::AudioBuffer<float> held(2, 512), expected(2, 512), silent(2, 512);
        plain.clear(); changed.clear(); isolated.clear(); held.clear(); expected.clear(); silent.clear();
        juce::MidiBuffer notes, change, other, wheel, initial;
        notes.addEvent(on, 0);
        change.addEvent(on, 0);
        change.addEvent(juce::MidiMessage::controllerEvent(1, 1, 127), 128);
        other.addEvent(on, 0);
        other.addEvent(juce::MidiMessage::controllerEvent(2, 1, 127), 128);
        wheel.addEvent(juce::MidiMessage::controllerEvent(1, 1, 127), 0);
        initial.addEvent(juce::MidiMessage::controllerEvent(1, 1, 127), 0);
        initial.addEvent(on, 0);
        reference->render(plain, notes, preset);
        modulated->render(changed, change, preset);
        otherChannel->render(isolated, other, preset);
        heldWheel->render(silent, wheel, SoundPreset::none);
        heldWheel->render(held, notes, preset);
        wheelBeforeNote->render(expected, initial, preset);

        float differenceBefore = 0.0f, differenceAfter = 0.0f, channelDifference = 0.0f, heldDifference = 0.0f;
        for (int sample = 0; sample < 512; ++sample)
        {
            const auto delta = std::abs(plain.getSample(0, sample) - changed.getSample(0, sample));
            if (sample < 128) differenceBefore += delta;
            else differenceAfter += delta;
            channelDifference += std::abs(plain.getSample(0, sample) - isolated.getSample(0, sample));
            heldDifference += std::abs(held.getSample(0, sample) - expected.getSample(0, sample));
        }
        check(differenceBefore == 0.0f && differenceAfter > 0.0001f,
              "Modulation must change the sound after the controller's sample position");
        check(channelDifference == 0.0f, "Modulation must only affect voices on its MIDI channel");
        check(heldDifference < 0.000001f && expected.getMagnitude(0, 0, 512) > 0.0f,
              "A wheel set while None is selected must apply to subsequently played notes");
    }

    {
        const auto harmonicRatio = [](auto sound, double sampleRate, float modulation, int harmonic)
        {
            sound.reset(sampleRate);
            double fundamentalSin = 0.0, fundamentalCos = 0.0, harmonicSin = 0.0, harmonicCos = 0.0;
            const auto length = static_cast<int>(sampleRate * 0.1);
            for (int i = 0; i < length; ++i)
            {
                const auto phase = juce::MathConstants<double>::twoPi * 300.0 * i / sampleRate;
                const auto sample = sound.nextSample(phase, modulation);
                fundamentalSin += sample * std::sin(phase);
                fundamentalCos += sample * std::cos(phase);
                harmonicSin += sample * std::sin(phase * harmonic);
                harmonicCos += sample * std::cos(phase * harmonic);
            }
            return std::hypot(harmonicSin, harmonicCos) / std::hypot(fundamentalSin, fundamentalCos);
        };
        for (const auto sampleRate : { 44100.0, 48000.0 })
        {
            check(harmonicRatio(StringSound {}, sampleRate, 1.0f, 3) > 2.0 * harmonicRatio(StringSound {}, sampleRate, 0.0f, 3),
                  "The modulation wheel must make String substantially brighter");
            check(harmonicRatio(Brass {}, sampleRate, 1.0f, 3) > 2.0 * harmonicRatio(Brass {}, sampleRate, 0.0f, 3),
                  "The modulation wheel must make Brass substantially brighter");
            for (const auto modulation : { 0.0f, 1.0f })
                check(harmonicRatio(Brass {}, sampleRate, modulation, 5) > 0.015,
                      "Brass must retain an audible triangle-like fifth harmonic across the modulation range");
        }
    }

    for (const auto preset : { SoundPreset::sweepPad, SoundPreset::string, SoundPreset::brass })
    {
        auto plainProcessor = std::make_unique<MidiMapperProcessor>();
        auto wheelProcessor = std::make_unique<MidiMapperProcessor>();
        juce::AudioBuffer<float> plain(2, 512), changed(2, 512);
        juce::MidiBuffer plainMidi, wheelMidi;
        for (auto* engine : { plainProcessor.get(), wheelProcessor.get() })
        {
            engine->setInputMonitorEnabled(false);
            engine->prepareToPlay(48000.0, 512);
            engine->setMappings({ mapping });
            engine->setSound(preset);
        }
        plainProcessor->processBlock(plain, plainMidi);
        wheelProcessor->processBlock(changed, wheelMidi);
        plainMidi.clear();
        wheelMidi.clear();
        plainMidi.addEvent(on, 0);
        wheelMidi.addEvent(on, 0);
        wheelMidi.addEvent(juce::MidiMessage::controllerEvent(1, 1, 127), 128);
        plainProcessor->processBlock(plain, plainMidi);
        wheelProcessor->processBlock(changed, wheelMidi);
        float difference = 0.0f;
        for (int sample = 128; sample < 512; ++sample)
            difference += std::abs(plain.getSample(0, sample) - changed.getSample(0, sample));
        bool forwardedWheel = false;
        for (const auto event : wheelMidi)
            forwardedWheel = forwardedWheel || (event.samplePosition == 128 && event.getMessage().isController()
                                                  && event.getMessage().getControllerNumber() == 1
                                                  && event.getMessage().getControllerValue() == 127);
        check(difference > 0.0001f && forwardedWheel && wheelMidi.getNumEvents() == 3,
              "Mapped chords must respond to the modulation wheel while preserving its MIDI output");
    }

    {
        const auto measure = [](double sampleRate, float modulation)
        {
            SweepPad pad;
            pad.reset(sampleRate);
            double fundamentalSin = 0.0, fundamentalCos = 0.0, thirdSin = 0.0, thirdCos = 0.0, energy = 0.0;
            const auto warmup = static_cast<int>(sampleRate * 0.1);
            const auto length = static_cast<int>(sampleRate * 0.1);
            for (int i = 0; i < warmup + length; ++i)
            {
                const auto phase = juce::MathConstants<double>::twoPi * 300.0 * i / sampleRate;
                const auto sample = pad.nextSample(phase, modulation);
                if (i >= warmup)
                {
                    fundamentalSin += sample * std::sin(phase);
                    fundamentalCos += sample * std::cos(phase);
                    thirdSin += sample * std::sin(phase * 3.0);
                    thirdCos += sample * std::cos(phase * 3.0);
                    energy += sample * sample;
                }
            }
            return std::make_pair(std::hypot(thirdSin, thirdCos) / std::hypot(fundamentalSin, fundamentalCos),
                                  std::sqrt(energy / length));
        };
        for (const auto sampleRate : { 44100.0, 48000.0 })
        {
            const auto dark = measure(sampleRate, 0.0f);
            const auto bright = measure(sampleRate, 1.0f);
            check(dark.second > 0.01 && bright.first > dark.first * 5.0,
                  "Sweep Pad must remain audible while sweeping from dark to substantially brighter");
        }
    }

    processor->setSound(SoundPreset::hollowPad);
    render({ { on, 64 } });
    const auto padMagnitude = audio.getMagnitude(0, 64, 448);
    check(audio.getMagnitude(0, 0, 64) == 0.0f && padMagnitude > 0.0f
              && audio.getMagnitude(1, 64, 448) > 0.0f,
          "Hollow Pad must render stereo audio starting at the mapped MIDI event");
    check(midi.getNumEvents() == 2 && (*midi.begin()).samplePosition == 64
              && (*midi.begin()).getMessage().getNoteNumber() == 64,
          "Rendering audio must preserve mapped MIDI and its timing");
    render({ { juce::MidiMessage::controllerEvent(1, 64, 127), 0 }, { off, 1 } });
    for (int i = 0; i < 80; ++i)
        render();
    check(audio.getMagnitude(0, 0, 512) > 0.001f, "Sustain pedal must hold released voices");
    render({ { juce::MidiMessage::controllerEvent(1, 64, 0), 0 } });
    for (int i = 0; i < 90; ++i)
        render();
    check(audio.getMagnitude(0, 0, 512) == 0.0f, "Releasing sustain must let voices fade out");

    processor->setSound(SoundPreset::electricPiano);
    render({ { on, 64 } });
    const auto pianoMagnitude = audio.getMagnitude(0, 64, 448);
    check(pianoMagnitude > 0.0f && std::abs(pianoMagnitude - padMagnitude) > 0.0001f,
          "Electric Piano must produce a distinct audible sound");
    render({ { juce::MidiMessage::allSoundOff(1), 32 } });
    check(audio.getMagnitude(0, 32, 480) == 0.0f, "All-sound-off must stop voices immediately");
    render({ { off, 0 } });
    render({ { on, 0 } });
    processor->setSound(SoundPreset::none);
    render();
    check(audio.getMagnitude(0, 0, 512) == 0.0f, "Selecting None must stop sounding voices");
    render({ { off, 0 } });

    processor->setSound(SoundPreset::hollowPad);
    processor->setLatchEnabled(true);
    render();
    render({ { on, 0 } });
    render({ { off, 0 } });
    for (int i = 0; i < 50; ++i)
        render();
    check(audio.getMagnitude(0, 0, 512) > 0.001f, "Latch must hold the built-in chord");
    render({ { on, 0 } });
    for (int i = 0; i < 90; ++i)
        render();
    check(audio.getMagnitude(0, 0, 512) == 0.0f, "Unlatching must release the built-in chord");
    processor->setLatchEnabled(false);
    processor->setMonitorEnabled(true);
    render();
    processor->requestMonitor(0, processor->getMappingsRevision());
    render();
    check(audio.getMagnitude(0, 0, 512) > 0.0f && midi.getNumEvents() == 2,
          "Monitoring a mapping must play the built-in sound and emit MIDI");
    processor->setMonitorEnabled(false);
    render();

    juce::MemoryBlock state;
    processor->getStateInformation(state);
    auto restored = std::make_unique<MidiMapperProcessor>();
    restored->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
    check(restored->getSound() == SoundPreset::hollowPad, "Project state must restore the selected sound");
    const auto oldWarmPad = juce::String::fromUTF8(static_cast<const char*>(state.getData()),
                                                  static_cast<int>(state.getSize()))
                                .replace("\"hollowPad\"", "\"warmPad\"");
    restored->setStateInformation(oldWarmPad.toRawUTF8(), static_cast<int>(oldWarmPad.getNumBytesAsUTF8()));
    check(restored->getSound() == SoundPreset::sweepPad && restored->getMappings().size() == 1,
          "Old Warm Pad states must retain mappings and load Sweep Pad");
    restored->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
    const char invalid[] = "{\"version\":1,\"maps\":[],\"sound\":\"invalid\"}";
    restored->setStateInformation(invalid, static_cast<int>(sizeof(invalid) - 1));
    check(restored->getSound() == SoundPreset::hollowPad && restored->getMappings().size() == 1,
          "An invalid sound must reject the entire state without changing the existing project");
    const char legacy[] = "{\"version\":1,\"maps\":[]}";
    restored->setStateInformation(legacy, static_cast<int>(sizeof(legacy) - 1));
    check(restored->getSound() == SoundPreset::none, "Older projects must default to no sound");

    auto editor = std::make_unique<MidiMapperEditor>(*restored);
    juce::ComboBox* sound = nullptr;
    for (auto* child : editor->getChildren())
        if (auto* box = dynamic_cast<juce::ComboBox*>(child))
            if (box->getName() == "Sound")
                sound = box;
    check(sound != nullptr && sound->isVisible() && sound->getSelectedId() == 1,
          "The editor must expose the current sound selection");
    if (sound != nullptr)
    {
        check(sound->getNumItems() == 9, "The sound menu must offer the available sounds");
        const juce::StringArray expectedSounds { "None", "Brass", "Church Organ", "Electric Piano", "Hollow Pad",
                                                 "Piano", "Rock Organ", "String", "Sweep Pad" };
        for (int i = 0; i < expectedSounds.size(); ++i)
            check(sound->getItemText(i) == expectedSounds[i], "None must be first, followed by sounds sorted by name");
        sound->setSelectedId(5, juce::sendNotificationAsync);
        juce::Thread::sleep(50);
        juce::Timer::callPendingTimersSynchronously();
        check(sound->getSelectedId() == 5,
              "The editor timer must not overwrite a pending asynchronous sound selection");
        sound->onChange();
        check(restored->getSound() == SoundPreset::piano,
              "The pending sound selection must update the processor");
        sound->setSelectedId(1, juce::sendNotificationSync);
        auto* soundText = sound->getChildComponent(0);
        check(soundText != nullptr, "The sound menu must have a visible selection");
        if (soundText != nullptr)
        {
            const juce::Point<float> position(5.0f, 5.0f);
            const auto time = juce::Time::getCurrentTime();
            const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(), position,
                                         juce::ModifierKeys(), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                         soundText, soundText, time, position, time, 0, false);
            juce::MouseWheelDetails wheel {};
            wheel.deltaY = -0.25f;
            soundText->mouseWheelMove(event, wheel);
            check(sound->getSelectedId() == 9, "Scrolling down over the sound must select the next choice");
            wheel.deltaY = 0.3f;
            soundText->mouseWheelMove(event, wheel);
            check(sound->getSelectedId() == 1, "Scrolling up over the sound must select the previous choice");
            sound->setSelectedId(1, juce::sendNotificationSync);
            wheel.deltaY = 0.3f;
            soundText->mouseWheelMove(event, wheel);
            check(sound->getSelectedId() == 1, "Scrolling above the first sound must not wrap");
            sound->setSelectedId(6, juce::sendNotificationSync);
            wheel.deltaY = -0.4f;
            soundText->mouseWheelMove(event, wheel);
            check(sound->getSelectedId() == 6, "Scrolling past the last sound must not wrap");
        }
        for (const auto choice : { std::pair<int, SoundPreset> { 4, SoundPreset::hollowPad },
                                   { 5, SoundPreset::piano }, { 6, SoundPreset::sweepPad },
                                   { 7, SoundPreset::churchOrgan }, { 8, SoundPreset::rockOrgan },
                                   { 9, SoundPreset::brass }, { 10, SoundPreset::string } })
        {
            sound->setSelectedId(choice.first, juce::sendNotificationSync);
            check(restored->getSound() == choice.second, "Each new sound must be selectable in the menu");
        }
        const auto revision = restored->getMappingsRevision();
        sound->setSelectedId(3, juce::sendNotificationSync);
        check(restored->getSound() == SoundPreset::electricPiano && restored->getMappingsRevision() == revision,
              "Changing the sound must update the processor without changing mapping revisions");
        sound->setSelectedId(5, juce::sendNotificationAsync);
        restored->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        sound->onChange();
        check(restored->getSound() == SoundPreset::hollowPad,
              "A pending selection must not overwrite newly restored project state");
        for (int i = 0; i < 20 && sound->getSelectedId() != 4; ++i)
        {
            juce::Thread::sleep(20);
            juce::Timer::callPendingTimersSynchronously();
        }
        check(sound->getSelectedId() == 4, "Restoring state must update the open sound menu");
    }
}
