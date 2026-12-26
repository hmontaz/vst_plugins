#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "MonitorSettings.h"
#include <cmath>

MidiMapperProcessor::MidiMapperProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)) {}

void MidiMapperProcessor::prepareToPlay(double sampleRate, int)
{
    static_assert(MonitorSettings::durationMs > 0, "Monitor duration must be positive");
    static_assert(MonitorSettings::velocity >= 1 && MonitorSettings::velocity <= 127,
                  "Monitor velocity must be a MIDI velocity");
    clearNotes();
    mappingEngine.prepare();
    soundEngine.prepare(sampleRate);
    monitorDurationSamples = juce::jmax<std::int64_t>(
        1, static_cast<std::int64_t>(std::llround(sampleRate * MonitorSettings::durationMs / 1000.0)));
    consumedMonitorRequest = monitorRequestSequence.load();
}

void MidiMapperProcessor::releaseResources()
{
    clearNotes();
    mappingEngine.reset();
    soundEngine.reset();
}

void MidiMapperProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    const auto state = mappingStore.copyState();
    const auto [width, height] = getEditorSize();
    destination = MappingState::serialize(state.mappings,
                                          { state.latchEnabled, state.monitorEnabled, width, height, getSound(),
                                            state.inputMonitorEnabled });
}

void MidiMapperProcessor::setStateInformation(const void* data, int size)
{
    if (size == 0)
        return;
    std::vector<NoteMapping> restored;
    MappingState::Settings settings;
    const auto result = MappingState::deserialize(data, size, restored, settings);
    if (result.failed())
    {
        juce::Logger::writeToLog("Cannot restore MIDI Mapper state: " + result.getErrorMessage());
        return;
    }
    editorSize.store((static_cast<std::uint64_t>(settings.windowWidth) << 32)
                     | static_cast<std::uint32_t>(settings.windowHeight));
    mappingStore.replaceState(std::move(restored), settings);
    setSound(settings.sound);
    ++stateRestoreGeneration;
}

void MidiMapperProcessor::setLatchEnabled(bool enabled)
{
    mappingStore.setLatchEnabled(enabled);
}

bool MidiMapperProcessor::isLatchEnabled() const
{
    return mappingStore.copyState().latchEnabled;
}

void MidiMapperProcessor::setMonitorEnabled(bool enabled)
{
    mappingStore.setMonitorEnabled(enabled);
}

bool MidiMapperProcessor::isMonitorEnabled() const
{
    return mappingStore.copyState().monitorEnabled;
}

void MidiMapperProcessor::setInputMonitorEnabled(bool enabled)
{
    mappingStore.setInputMonitorEnabled(enabled);
}

bool MidiMapperProcessor::isInputMonitorEnabled() const
{
    return mappingStore.copyState().inputMonitorEnabled;
}

void MidiMapperProcessor::setSound(SoundPreset newSound) noexcept
{
    sound.store(newSound, std::memory_order_relaxed);
}

SoundPreset MidiMapperProcessor::getSound() const noexcept
{
    return sound.load(std::memory_order_relaxed);
}

void MidiMapperProcessor::requestMonitor(int row, std::uint64_t revision) noexcept
{
    ++monitorRequestSequence;
    monitorRequestRow.store(row);
    monitorRequestRevision.store(revision);
    ++monitorRequestSequence;
}

void MidiMapperProcessor::setEditorSize(int width, int height) noexcept
{
    if (width > 0 && height > 0)
        editorSize.store((static_cast<std::uint64_t>(width) << 32) | static_cast<std::uint32_t>(height));
}

std::pair<int, int> MidiMapperProcessor::getEditorSize() const noexcept
{
    const auto size = editorSize.load();
    return { static_cast<int>(size >> 32), static_cast<int>(size & 0xffffffffu) };
}

std::uint64_t MidiMapperProcessor::getStateRestoreGeneration() const noexcept
{
    return stateRestoreGeneration.load();
}

std::vector<NoteMapping> MidiMapperProcessor::getMappings(std::uint64_t* revision) const
{
    return mappingStore.copyMappings(revision);
}

void MidiMapperProcessor::setMappings(std::vector<NoteMapping> mappings)
{
    mappingStore.replaceMappings(std::move(mappings));
}

bool MidiMapperProcessor::setMappingsIfRevision(std::vector<NoteMapping> mappings, std::uint64_t expectedRevision)
{
    return mappingStore.replaceMappingsIfRevision(std::move(mappings), expectedRevision);
}

bool MidiMapperProcessor::beginEditing(std::uint64_t expectedRevision, std::uint64_t& editingRevision)
{
    return mappingStore.beginEditing(expectedRevision, editingRevision);
}

void MidiMapperProcessor::setEditing(bool editing)
{
    mappingStore.setEditing(editing);
}

std::uint64_t MidiMapperProcessor::getMappingsRevision() const noexcept
{
    return mappingStore.revision();
}

bool MidiMapperProcessor::getLastMappingMatch(std::uint64_t& sequence, std::uint64_t& revision, int& row) const noexcept
{
    const auto before = matchSequence.load();
    if ((before & 1u) != 0)
        return false;
    const auto matchedRevision = matchRevision.load();
    const auto matchedRow = matchRow.load();
    if (before != matchSequence.load())
        return false;
    sequence = before;
    revision = matchedRevision;
    row = matchedRow;
    return true;
}

void MidiMapperProcessor::clearNotes() noexcept
{
    latchedInput.store(-1, std::memory_order_relaxed);
    for (auto& note : notes)
        note.store(0, std::memory_order_relaxed);
    for (auto& note : outputNotes)
        note.store(0, std::memory_order_relaxed);
    for (auto& channel : outputNoteCounts)
        channel.fill(0);
}

std::uint16_t MidiMapperProcessor::getNoteChannels(int note) const noexcept
{
    return notes[static_cast<std::size_t>(note)].load(std::memory_order_relaxed);
}

std::uint16_t MidiMapperProcessor::getDisplayedNoteChannels(int note) const noexcept
{
    const auto latched = latchedInput.load(std::memory_order_relaxed);
    const auto latchMask = latched >= 0 && latched % 128 == note
        ? static_cast<std::uint16_t>(1u << (latched / 128)) : 0;
    return static_cast<std::uint16_t>(getNoteChannels(note)
        | learnedNotes[static_cast<std::size_t>(note)].load(std::memory_order_relaxed) | latchMask);
}

std::uint16_t MidiMapperProcessor::getOutputNoteChannels(int note) const noexcept
{
    return outputNotes[static_cast<std::size_t>(note)].load(std::memory_order_relaxed);
}

void MidiMapperProcessor::updateOutputNotes(const juce::MidiBuffer& midi) noexcept
{
    for (const auto metadata : midi)
    {
        if (metadata.numBytes != 3 || (metadata.data[0] & 0xf0) == 0xf0)
            continue;
        const auto message = metadata.getMessage();
        const auto channel = message.getChannel();
        if (channel < 1 || channel > 16)
            continue;
        const auto mask = static_cast<std::uint16_t>(1u << (channel - 1));
        auto& counts = outputNoteCounts[static_cast<std::size_t>(channel - 1)];
        if (message.isNoteOn())
        {
            const auto note = static_cast<std::size_t>(message.getNoteNumber());
            ++counts[note];
            outputNotes[note].fetch_or(mask, std::memory_order_relaxed);
        }
        else if (message.isNoteOff())
        {
            const auto note = static_cast<std::size_t>(message.getNoteNumber());
            if (counts[note] != 0 && --counts[note] == 0)
                outputNotes[note].fetch_and(static_cast<std::uint16_t>(~mask), std::memory_order_relaxed);
        }
        else if (message.isAllNotesOff() || message.isAllSoundOff())
        {
            counts.fill(0);
            for (auto& note : outputNotes)
                note.fetch_and(static_cast<std::uint16_t>(~mask), std::memory_order_relaxed);
        }
    }
}

void MidiMapperProcessor::toggleLearnedNote(int note) noexcept
{
    const auto index = static_cast<std::size_t>(note);
    const bool selected = learnedNotes[index].load(std::memory_order_relaxed) != 0;
    manuallyDeselected[index].store(selected, std::memory_order_relaxed);
    if (selected)
        learnedNotes[index].store(0, std::memory_order_relaxed);
    else
        learnedNotes[index].fetch_or(1, std::memory_order_relaxed);
}

void MidiMapperProcessor::clearLearnedNotes() noexcept
{
    for (std::size_t i = 0; i < learnedNotes.size(); ++i)
    {
        manuallyDeselected[i].store(true, std::memory_order_relaxed);
        learnedNotes[i].store(0, std::memory_order_relaxed);
    }
}

void MidiMapperProcessor::setLearnEnabled(bool enabled) noexcept
{
    learnEnabled.store(enabled, std::memory_order_relaxed);
    if (enabled)
        for (std::size_t i = 0; i < notes.size(); ++i)
        {
            manuallyDeselected[i].store(false, std::memory_order_relaxed);
            learnedNotes[i].fetch_or(notes[i].load(std::memory_order_relaxed), std::memory_order_relaxed);
        }
}

bool MidiMapperProcessor::isLearnEnabled() const noexcept
{
    return learnEnabled.load(std::memory_order_relaxed);
}

void MidiMapperProcessor::setSelectedNotes(bool output, const std::array<bool, 128>& selected) noexcept
{
    for (std::size_t i = 0; i < selected.size(); ++i)
    {
        if (output)
            outputLearnedNotes[i].store(selected[i], std::memory_order_relaxed);
        else
        {
            manuallyDeselected[i].store(false, std::memory_order_relaxed);
            learnedNotes[i].store(selected[i] ? 1 : 0, std::memory_order_relaxed);
        }
    }
}

std::array<bool, 128> MidiMapperProcessor::getSelectedNotes(bool output) const noexcept
{
    std::array<bool, 128> result {};
    for (std::size_t i = 0; i < result.size(); ++i)
        result[i] = output ? outputLearnedNotes[i].load(std::memory_order_relaxed)
                           : learnedNotes[i].load(std::memory_order_relaxed) != 0;
    return result;
}

void MidiMapperProcessor::toggleOutputNote(int note) noexcept
{
    auto& selected = outputLearnedNotes[static_cast<std::size_t>(note)];
    selected.store(! selected.load(std::memory_order_relaxed), std::memory_order_relaxed);
}

void MidiMapperProcessor::clearOutputNotes() noexcept
{
    for (auto& note : outputLearnedNotes)
        note.store(false, std::memory_order_relaxed);
}

void MidiMapperProcessor::setOutputLearnEnabled(bool enabled) noexcept
{
    outputLearnEnabled.store(enabled, std::memory_order_relaxed);
    if (enabled)
        for (std::size_t i = 0; i < notes.size(); ++i)
            if (notes[i].load(std::memory_order_relaxed) != 0)
                outputLearnedNotes[i].store(true, std::memory_order_relaxed);
}

bool MidiMapperProcessor::isOutputLearnEnabled() const noexcept
{
    return outputLearnEnabled.load(std::memory_order_relaxed);
}

void MidiMapperProcessor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    audio.clear();

    for (const auto metadata : midi)
    {
        if (metadata.numBytes != 3 || (metadata.data[0] & 0xf0) == 0xf0)
            continue;

        const auto message = metadata.getMessage();
        const auto channel = message.getChannel();
        if (channel < 1 || channel > 16)
            continue;

        const auto mask = static_cast<std::uint16_t>(1u << (channel - 1));
        if (message.isNoteOn())
        {
            const auto index = static_cast<std::size_t>(message.getNoteNumber());
            manuallyDeselected[index].store(false, std::memory_order_relaxed);
            notes[index].fetch_or(mask, std::memory_order_relaxed);
            if (learnEnabled.load(std::memory_order_relaxed))
                learnedNotes[index].fetch_or(mask, std::memory_order_relaxed);
            if (outputLearnEnabled.load(std::memory_order_relaxed))
                outputLearnedNotes[index].store(true, std::memory_order_relaxed);
        }
        else if (message.isNoteOff())
        {
            const auto index = static_cast<std::size_t>(message.getNoteNumber());
            const auto previouslyHeld = notes[index].fetch_and(
                static_cast<std::uint16_t>(~mask), std::memory_order_relaxed);
            if (learnEnabled.load(std::memory_order_relaxed)
                && ! manuallyDeselected[index].load(std::memory_order_relaxed))
                learnedNotes[index].fetch_or(static_cast<std::uint16_t>(previouslyHeld & mask),
                                             std::memory_order_relaxed);
        }
        else if (message.isAllNotesOff() || message.isAllSoundOff())
            for (std::size_t i = 0; i < notes.size(); ++i)
            {
                const auto previouslyHeld = notes[i].fetch_and(
                    static_cast<std::uint16_t>(~mask), std::memory_order_relaxed);
                if (learnEnabled.load(std::memory_order_relaxed)
                    && ! manuallyDeselected[i].load(std::memory_order_relaxed))
                    learnedNotes[i].fetch_or(static_cast<std::uint16_t>(previouslyHeld & mask),
                                             std::memory_order_relaxed);
            }

    }
    const auto& routing = mappingStore.acquire();
    std::optional<int> monitorRequest;
    if (audio.getNumSamples() > 0)
    {
        const auto sequence = monitorRequestSequence.load();
        if ((sequence & 1u) == 0 && sequence != consumedMonitorRequest)
        {
            const auto row = monitorRequestRow.load();
            const auto revision = monitorRequestRevision.load();
            if (sequence == monitorRequestSequence.load())
            {
                monitorRequest = revision == routing.revision ? row : -1;
                consumedMonitorRequest = sequence;
            }
        }
    }
    const auto matchedRow = mappingEngine.process(midi, routing, audio.getNumSamples(),
                                                   monitorRequest, monitorDurationSamples);
    latchedInput.store(mappingEngine.getLatchedInput(), std::memory_order_relaxed);
    if (matchedRow.has_value())
    {
        ++matchSequence;
        matchRevision.store(routing.revision);
        matchRow.store(*matchedRow);
        ++matchSequence;
    }
    mappingStore.release();
    updateOutputNotes(midi);
    const juce::ScopedNoDenormals noDenormals;
    soundEngine.render(audio, midi, getSound());
}

juce::AudioProcessorEditor* MidiMapperProcessor::createEditor()
{
    return new MidiMapperEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MidiMapperProcessor();
}
