#pragma once

#include "MidiMappingEngine.h"
#include "SoundEngine.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <cstdint>
#include <utility>

class MidiMapperProcessor final : public juce::AudioProcessor
{
public:
    MidiMapperProcessor();

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "MIDI Mapper"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    std::vector<NoteMapping> getMappings(std::uint64_t* revision = nullptr) const;
    void setMappings(std::vector<NoteMapping> mappings);
    bool setMappingsIfRevision(std::vector<NoteMapping> mappings, std::uint64_t expectedRevision);
    bool beginEditing(std::uint64_t expectedRevision, std::uint64_t& editingRevision);
    void setEditing(bool editing);
    std::uint64_t getMappingsRevision() const noexcept;
    bool getLastMappingMatch(std::uint64_t& sequence, std::uint64_t& revision, int& row) const noexcept;
    void setLatchEnabled(bool enabled);
    bool isLatchEnabled() const;
    void setMonitorEnabled(bool enabled);
    bool isMonitorEnabled() const;
    void setInputMonitorEnabled(bool enabled);
    bool isInputMonitorEnabled() const;
    void setSound(SoundPreset sound) noexcept;
    SoundPreset getSound() const noexcept;
    void requestMonitor(int row, std::uint64_t revision) noexcept;
    void setEditorSize(int width, int height) noexcept;
    std::pair<int, int> getEditorSize() const noexcept;
    std::uint64_t getStateRestoreGeneration() const noexcept;

    std::uint16_t getNoteChannels(int note) const noexcept;
    std::uint16_t getDisplayedNoteChannels(int note) const noexcept;
    std::uint16_t getOutputNoteChannels(int note) const noexcept;
    void toggleLearnedNote(int note) noexcept;
    void clearLearnedNotes() noexcept;
    void setLearnEnabled(bool enabled) noexcept;
    bool isLearnEnabled() const noexcept;
    void setSelectedNotes(bool output, const std::array<bool, 128>& selected) noexcept;
    std::array<bool, 128> getSelectedNotes(bool output) const noexcept;
    void toggleOutputNote(int note) noexcept;
    void clearOutputNotes() noexcept;
    void setOutputLearnEnabled(bool enabled) noexcept;
    bool isOutputLearnEnabled() const noexcept;

private:
    void clearNotes() noexcept;
    void updateOutputNotes(const juce::MidiBuffer& midi) noexcept;

    MappingStore mappingStore;
    MidiMappingEngine mappingEngine;
    SoundEngine soundEngine;
    std::atomic<SoundPreset> sound { SoundPreset::piano };
    std::atomic<std::uint64_t> matchSequence { 0 };
    std::atomic<std::uint64_t> matchRevision { 0 };
    std::atomic<int> matchRow { -1 };
    std::atomic<int> latchedInput { -1 };
    std::atomic<std::uint64_t> monitorRequestSequence { 0 };
    std::atomic<std::uint64_t> monitorRequestRevision { 0 };
    std::atomic<int> monitorRequestRow { -1 };
    std::uint64_t consumedMonitorRequest = 0;
    std::int64_t monitorDurationSamples = 1;
    std::atomic<std::uint64_t> editorSize { 0 };
    std::atomic<std::uint64_t> stateRestoreGeneration { 0 };
    std::array<std::atomic<std::uint16_t>, 128> notes {};
    std::array<std::atomic<std::uint16_t>, 128> outputNotes {};
    std::array<std::array<std::uint64_t, 128>, 16> outputNoteCounts {};
    std::array<std::atomic<std::uint16_t>, 128> learnedNotes {};
    std::array<std::atomic<bool>, 128> manuallyDeselected {};
    std::atomic<bool> learnEnabled { false };
    std::array<std::atomic<bool>, 128> outputLearnedNotes {};
    std::atomic<bool> outputLearnEnabled { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MidiMapperProcessor)
};
