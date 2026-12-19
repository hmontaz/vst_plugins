#include "MidiMappingEngine.h"
#include "MonitorSettings.h"

void MidiMappingEngine::prepare()
{
    reset();
    outputBuffer.ensureSize(65536);
}

void MidiMappingEngine::reset() noexcept
{
    for (auto& channel : activeInputs)
        for (auto& input : channel)
        {
            input.outputNotes.reset();
            input.outputChannel = 0;
            input.heldCount = 0;
            input.mappingIndex = -1;
        }
    for (auto& channel : outputReferences)
        channel.fill(0);
    for (auto& channel : passthroughInputs)
        channel.fill(0);
    monitorNotes.reset();
    monitorRemainingSamples = 0;
    monitorChannel = 0;
    latchedChannel = 0;
    latchedNote = -1;
}

void MidiMappingEngine::panic(int samplePosition)
{
    for (int channel = 1; channel <= 16; ++channel)
        outputBuffer.addEvent(juce::MidiMessage::allSoundOff(channel), samplePosition);
    reset();
}

void MidiMappingEngine::releaseInput(int channel, int note, int samplePosition)
{
    auto& input = activeInputs[static_cast<std::size_t>(channel - 1)][static_cast<std::size_t>(note)];
    if (input.outputChannel == 0 || --input.heldCount != 0)
        return;
    auto& references = outputReferences[static_cast<std::size_t>(input.outputChannel - 1)];
    for (int outputNote = 0; outputNote < 128; ++outputNote)
        if (input.outputNotes.test(static_cast<std::size_t>(outputNote)))
        {
            auto& count = references[static_cast<std::size_t>(outputNote)];
            if (--count == 0)
                outputBuffer.addEvent(juce::MidiMessage::noteOff(input.outputChannel, outputNote), samplePosition);
        }
    input.outputNotes.reset();
    input.outputChannel = 0;
    input.mappingIndex = -1;
}

void MidiMappingEngine::releaseMonitor(int samplePosition)
{
    if (monitorChannel == 0)
        return;
    auto& references = outputReferences[static_cast<std::size_t>(monitorChannel - 1)];
    for (int note = 0; note < 128; ++note)
        if (monitorNotes.test(static_cast<std::size_t>(note)))
        {
            auto& count = references[static_cast<std::size_t>(note)];
            if (--count == 0)
                outputBuffer.addEvent(juce::MidiMessage::noteOff(monitorChannel, note), samplePosition);
        }
    monitorNotes.reset();
    monitorRemainingSamples = 0;
    monitorChannel = 0;
}

void MidiMappingEngine::startMonitor(const NoteMapping& mapping, std::int64_t durationSamples)
{
    monitorChannel = mapping.outputChannel != 0 ? mapping.outputChannel
                     : mapping.inputChannel != 0 ? mapping.inputChannel : 1;
    monitorRemainingSamples = durationSamples;
    auto& references = outputReferences[static_cast<std::size_t>(monitorChannel - 1)];
    for (int note = 0; note < 128; ++note)
        if (mapping.outputNotes[static_cast<std::size_t>(note)])
        {
            monitorNotes.set(static_cast<std::size_t>(note));
            if (references[static_cast<std::size_t>(note)]++ == 0)
                outputBuffer.addEvent(juce::MidiMessage::noteOn(
                    monitorChannel, note, static_cast<juce::uint8>(MonitorSettings::velocity)), 0);
        }
    if (monitorNotes.none())
        monitorChannel = 0;
}

std::optional<int> MidiMappingEngine::process(juce::MidiBuffer& midi, const RoutingState& routing, int numSamples,
                                              std::optional<int> monitorRequest,
                                              std::int64_t monitorDurationSamples)
{
    std::optional<int> matchedIndex;
    outputBuffer.clear();
    if (routing.panicGeneration != appliedPanicGeneration)
    {
        panic(0);
        appliedPanicGeneration = routing.panicGeneration;
    }

    if (numSamples > 0)
    {
        if (! routing.monitorEnabled || routing.editing || monitorRequest.has_value())
            releaseMonitor(0);
        if (monitorRequest.has_value() && routing.monitorEnabled && ! routing.editing
            && *monitorRequest >= 0 && *monitorRequest < static_cast<int>(routing.mappings.size()))
            startMonitor(routing.mappings[static_cast<std::size_t>(*monitorRequest)], monitorDurationSamples);
    }

    for (const auto metadata : midi)
    {
        if (monitorChannel != 0 && monitorRemainingSamples < numSamples
            && monitorRemainingSamples <= metadata.samplePosition)
            releaseMonitor(static_cast<int>(monitorRemainingSamples));
        if (metadata.numBytes != 3 || (metadata.data[0] & 0xf0) == 0xf0)
        {
            outputBuffer.addEvent(metadata.data, metadata.numBytes, metadata.samplePosition);
            continue;
        }
        const auto message = metadata.getMessage();
        const auto channel = message.getChannel();
        if (channel < 1 || channel > 16)
        {
            outputBuffer.addEvent(metadata.data, metadata.numBytes, metadata.samplePosition);
            continue;
        }
        if ((message.isAllNotesOff() || message.isAllSoundOff()) && channel == monitorChannel)
            releaseMonitor(metadata.samplePosition);
        if (routing.editing)
        {
            auto& passed = passthroughInputs[static_cast<std::size_t>(channel - 1)];
            if (message.isNoteOn())
                ++passed[static_cast<std::size_t>(message.getNoteNumber())];
            else if (message.isNoteOff())
            {
                auto& count = passed[static_cast<std::size_t>(message.getNoteNumber())];
                if (count != 0)
                    --count;
            }
            else if (message.isAllNotesOff() || message.isAllSoundOff())
                passed.fill(0);
            outputBuffer.addEvent(metadata.data, metadata.numBytes, metadata.samplePosition);
        }
        else if (message.isNoteOn())
        {
            matchedIndex = -1;
            const auto note = message.getNoteNumber();
            if (routing.latchEnabled && latchedChannel != 0)
            {
                const bool sameInput = latchedChannel == channel && latchedNote == note;
                releaseInput(latchedChannel, latchedNote, metadata.samplePosition);
                latchedChannel = 0;
                latchedNote = -1;
                if (sameInput)
                    continue;
            }
            auto& passed = passthroughInputs[static_cast<std::size_t>(channel - 1)][static_cast<std::size_t>(note)];
            if (passed != 0)
            {
                ++passed;
                outputBuffer.addEvent(metadata.data, metadata.numBytes, metadata.samplePosition);
                continue;
            }
            if (routing.latchEnabled)
            {
                latchedChannel = channel;
                latchedNote = note;
            }
            auto& input = activeInputs[static_cast<std::size_t>(channel - 1)][static_cast<std::size_t>(note)];
            if (input.outputChannel != 0)
            {
                ++input.heldCount;
                matchedIndex = input.mappingIndex;
                continue;
            }
            for (std::size_t index = 0; index < routing.mappings.size(); ++index)
            {
                const auto& mapping = routing.mappings[index];
                if (! mapping.isComplete() || (mapping.inputChannel != 0 && mapping.inputChannel != channel)
                    || ! mapping.matchesInputNote(note))
                    continue;
                input.outputChannel = mapping.outputChannel == 0 ? channel : mapping.outputChannel;
                input.heldCount = 1;
                input.mappingIndex = static_cast<int>(index);
                matchedIndex = input.mappingIndex;
                auto& references = outputReferences[static_cast<std::size_t>(input.outputChannel - 1)];
                for (int outputNote = 0; outputNote < 128; ++outputNote)
                    if (mapping.outputNotes[static_cast<std::size_t>(outputNote)])
                    {
                        input.outputNotes.set(static_cast<std::size_t>(outputNote));
                        if (references[static_cast<std::size_t>(outputNote)]++ == 0)
                            outputBuffer.addEvent(juce::MidiMessage::noteOn(
                                input.outputChannel, outputNote, message.getVelocity()), metadata.samplePosition);
                    }
                break;
            }
        }
        else if (message.isNoteOff())
        {
            const auto note = message.getNoteNumber();
            auto& passed = passthroughInputs[static_cast<std::size_t>(channel - 1)][static_cast<std::size_t>(note)];
            if (passed != 0)
            {
                --passed;
                outputBuffer.addEvent(metadata.data, metadata.numBytes, metadata.samplePosition);
            }
            else if (! routing.latchEnabled)
                releaseInput(channel, note, metadata.samplePosition);
        }
        else
        {
            if (message.isAllNotesOff() || message.isAllSoundOff())
            {
                if (latchedChannel == channel)
                {
                    latchedChannel = 0;
                    latchedNote = -1;
                }
                for (int note = 0; note < 128; ++note)
                {
                    auto& input = activeInputs[static_cast<std::size_t>(channel - 1)][static_cast<std::size_t>(note)];
                    if (input.outputChannel != 0)
                        input.heldCount = 1;
                    releaseInput(channel, note, metadata.samplePosition);
                }
                passthroughInputs[static_cast<std::size_t>(channel - 1)].fill(0);
            }
            outputBuffer.addEvent(metadata.data, metadata.numBytes, metadata.samplePosition);
        }
    }
    if (monitorChannel != 0 && monitorRemainingSamples < numSamples)
        releaseMonitor(static_cast<int>(monitorRemainingSamples));
    if (monitorChannel != 0)
        monitorRemainingSamples -= numSamples;
    midi.clear();
    midi.addEvents(outputBuffer, 0, -1, 0);
    return matchedIndex;
}
