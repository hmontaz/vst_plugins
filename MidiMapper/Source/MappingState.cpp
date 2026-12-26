#include "MappingState.h"
#include <algorithm>

bool NoteMapping::isComplete() const noexcept
{
    return std::any_of(inputNotes.begin(), inputNotes.end(), [](bool note) { return note; })
        && std::any_of(outputNotes.begin(), outputNotes.end(), [](bool note) { return note; });
}

bool NoteMapping::matchesInputNote(int note) const noexcept
{
    if (! ignoreInputOctave)
        return inputNotes[static_cast<std::size_t>(note)];
    for (int candidate = note % 12; candidate < 128; candidate += 12)
        if (inputNotes[static_cast<std::size_t>(candidate)])
            return true;
    return false;
}

namespace
{
juce::var writeNotes(const std::array<bool, 128>& notes)
{
    juce::Array<juce::var> result;
    for (int i = 0; i < 128; ++i)
        if (notes[static_cast<std::size_t>(i)])
            result.add(i);
    return result;
}

juce::var writeSide(int channel, const std::array<bool, 128>& notes)
{
    auto* side = new juce::DynamicObject();
    side->setProperty("channel", channel == 0 ? juce::var() : juce::var(channel));
    side->setProperty("notes", writeNotes(notes));
    return juce::var(side);
}

bool readSide(const juce::var& value, int& channel, std::array<bool, 128>& notes)
{
    auto* side = value.getDynamicObject();
    if (side == nullptr || ! side->hasProperty("channel") || ! side->hasProperty("notes"))
        return false;

    const auto channelValue = side->getProperty("channel");
    if (channelValue.isVoid())
        channel = 0;
    else if ((channelValue.isInt() || channelValue.isInt64())
             && static_cast<juce::int64>(channelValue) >= 1
             && static_cast<juce::int64>(channelValue) <= 16)
        channel = static_cast<int>(channelValue);
    else
        return false;

    const auto* array = side->getProperty("notes").getArray();
    if (array == nullptr || array->size() > 128)
        return false;
    for (const auto& noteValue : *array)
    {
        if (! (noteValue.isInt() || noteValue.isInt64()))
            return false;
        const auto note = static_cast<juce::int64>(noteValue);
        if (note < 0 || note > 127 || notes[static_cast<std::size_t>(note)])
            return false;
        notes[static_cast<std::size_t>(note)] = true;
    }
    return true;
}
}

juce::MemoryBlock MappingState::serialize(const std::vector<NoteMapping>& mappings, const Settings& settings)
{
    auto* root = new juce::DynamicObject();
    root->setProperty("version", 1);
    root->setProperty("latchEnabled", settings.latchEnabled);
    root->setProperty("monitorEnabled", settings.monitorEnabled);
    root->setProperty("inputMonitorEnabled", settings.inputMonitorEnabled);
    switch (settings.sound)
    {
        case SoundPreset::none:          root->setProperty("sound", "none"); break;
        case SoundPreset::electricPiano: root->setProperty("sound", "electricPiano"); break;
        case SoundPreset::hollowPad:     root->setProperty("sound", "hollowPad"); break;
        case SoundPreset::piano:         root->setProperty("sound", "piano"); break;
        case SoundPreset::sweepPad:      root->setProperty("sound", "sweepPad"); break;
        case SoundPreset::churchOrgan:   root->setProperty("sound", "churchOrgan"); break;
        case SoundPreset::rockOrgan:     root->setProperty("sound", "rockOrgan"); break;
        case SoundPreset::string:        root->setProperty("sound", "string"); break;
        case SoundPreset::brass:         root->setProperty("sound", "brass"); break;
    }
    if (settings.windowWidth > 0 && settings.windowHeight > 0)
    {
        auto* window = new juce::DynamicObject();
        window->setProperty("width", settings.windowWidth);
        window->setProperty("height", settings.windowHeight);
        root->setProperty("window", juce::var(window));
    }
    juce::Array<juce::var> entries;
    for (const auto& mapping : mappings)
    {
        auto* entry = new juce::DynamicObject();
        entry->setProperty("title", mapping.title);
        auto input = writeSide(mapping.inputChannel, mapping.inputNotes);
        input.getDynamicObject()->setProperty("ignoreOctave", mapping.ignoreInputOctave);
        entry->setProperty("input", input);
        entry->setProperty("output", writeSide(mapping.outputChannel, mapping.outputNotes));
        entries.add(juce::var(entry));
    }
    root->setProperty("maps", entries);
    const auto json = juce::JSON::toString(juce::var(root), true);
    return juce::MemoryBlock(json.toRawUTF8(), static_cast<std::size_t>(json.getNumBytesAsUTF8()));
}

juce::Result MappingState::deserialize(const void* data, int size, std::vector<NoteMapping>& mappings,
                                       Settings& settings)
{
    if (data == nullptr || size <= 0)
        return juce::Result::fail("Mapping state is empty");
    juce::var parsed;
    const auto text = juce::String::fromUTF8(static_cast<const char*>(data), size);
    const auto result = juce::JSON::parse(text, parsed);
    if (result.failed())
        return result;
    auto* root = parsed.getDynamicObject();
    if (root == nullptr || ! root->hasProperty("version") || ! root->getProperty("version").isInt()
        || static_cast<int>(root->getProperty("version")) != 1)
        return juce::Result::fail("Unsupported mapping state version");
    const auto* entries = root->getProperty("maps").getArray();
    if (entries == nullptr)
        return juce::Result::fail("Mapping state must contain a maps array");
    Settings decodedSettings;
    decodedSettings.inputMonitorEnabled = entries->isEmpty();
    if (root->hasProperty("sound"))
    {
        const auto value = root->getProperty("sound");
        if (! value.isString())
            return juce::Result::fail("Invalid sound setting in plugin state");
        const auto sound = value.toString();
        if (sound == "none") decodedSettings.sound = SoundPreset::none;
        else if (sound == "warmPad")
        {
            decodedSettings.sound = SoundPreset::sweepPad;
            juce::Logger::writeToLog("Warm Pad was removed; restoring Sweep Pad instead");
        }
        else if (sound == "electricPiano") decodedSettings.sound = SoundPreset::electricPiano;
        else if (sound == "hollowPad") decodedSettings.sound = SoundPreset::hollowPad;
        else if (sound == "piano") decodedSettings.sound = SoundPreset::piano;
        else if (sound == "sweepPad") decodedSettings.sound = SoundPreset::sweepPad;
        else if (sound == "churchOrgan") decodedSettings.sound = SoundPreset::churchOrgan;
        else if (sound == "rockOrgan") decodedSettings.sound = SoundPreset::rockOrgan;
        else if (sound == "string") decodedSettings.sound = SoundPreset::string;
        else if (sound == "brass") decodedSettings.sound = SoundPreset::brass;
        else return juce::Result::fail("Invalid sound setting in plugin state");
    }
    if (root->hasProperty("latchEnabled"))
    {
        const auto value = root->getProperty("latchEnabled");
        if (! value.isBool())
            return juce::Result::fail("Invalid latch setting in plugin state");
        decodedSettings.latchEnabled = static_cast<bool>(value);
    }
    if (root->hasProperty("monitorEnabled"))
    {
        const auto value = root->getProperty("monitorEnabled");
        if (! value.isBool())
            return juce::Result::fail("Invalid monitor setting in plugin state");
        decodedSettings.monitorEnabled = static_cast<bool>(value);
    }
    if (root->hasProperty("inputMonitorEnabled"))
    {
        const auto value = root->getProperty("inputMonitorEnabled");
        if (! value.isBool())
            return juce::Result::fail("Invalid input monitor setting in plugin state");
        decodedSettings.inputMonitorEnabled = static_cast<bool>(value);
    }
    if (root->hasProperty("window"))
    {
        const auto* window = root->getProperty("window").getDynamicObject();
        if (window == nullptr || ! window->hasProperty("width") || ! window->hasProperty("height"))
            return juce::Result::fail("Invalid window size in plugin state");
        const auto width = window->getProperty("width");
        const auto height = window->getProperty("height");
        if (! (width.isInt() || width.isInt64()) || ! (height.isInt() || height.isInt64())
            || static_cast<juce::int64>(width) <= 0 || static_cast<juce::int64>(width) > 10000
            || static_cast<juce::int64>(height) <= 0 || static_cast<juce::int64>(height) > 10000)
            return juce::Result::fail("Invalid window size in plugin state");
        decodedSettings.windowWidth = static_cast<int>(width);
        decodedSettings.windowHeight = static_cast<int>(height);
    }

    std::vector<NoteMapping> decoded;
    decoded.reserve(static_cast<std::size_t>(entries->size()));
    for (const auto& value : *entries)
    {
        auto* entry = value.getDynamicObject();
        NoteMapping mapping;
        if (entry == nullptr || ! entry->hasProperty("title") || ! entry->getProperty("title").isString()
            || ! readSide(entry->getProperty("input"), mapping.inputChannel, mapping.inputNotes)
            || ! readSide(entry->getProperty("output"), mapping.outputChannel, mapping.outputNotes))
            return juce::Result::fail("Invalid mapping in plugin state");
        mapping.title = entry->getProperty("title").toString();
        const auto* input = entry->getProperty("input").getDynamicObject();
        if (input->hasProperty("ignoreOctave"))
        {
            const auto octaveSetting = input->getProperty("ignoreOctave");
            if (! octaveSetting.isBool())
                return juce::Result::fail("Invalid ignore octave setting in plugin state");
            mapping.ignoreInputOctave = static_cast<bool>(octaveSetting);
        }
        decoded.push_back(std::move(mapping));
    }
    mappings = std::move(decoded);
    settings = decodedSettings;
    return juce::Result::ok();
}
