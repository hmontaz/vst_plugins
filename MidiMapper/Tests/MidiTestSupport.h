#pragma once

#include "TestSupport.h"
#include "../Source/PluginProcessor.h"
#include <cstring>

inline void processPassthrough(TestContext& check, MidiMapperProcessor& processor,
                               juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi,
                               const juce::MidiMessage& message)
{
    midi.clear();
    midi.addEvent(message, 17);
    processor.processBlock(audio, midi);
    if (midi.getNumEvents() != 1)
    {
        check(false, "MIDI input must pass through unchanged");
        return;
    }
    const auto event = *midi.begin();
    const auto result = event.getMessage();
    check(event.samplePosition == 17 && result.getRawDataSize() == message.getRawDataSize()
              && std::memcmp(result.getRawData(), message.getRawData(),
                             static_cast<std::size_t>(message.getRawDataSize())) == 0,
          "MIDI input must pass through unchanged");
}
