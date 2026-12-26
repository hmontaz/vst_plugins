#include "MappingStore.h"
#include <algorithm>

MappingStore::MappingStore()
{
    snapshots.push_back(std::make_unique<RoutingState>());
    current.store(snapshots.back().get());
}

std::vector<NoteMapping> MappingStore::copyMappings(std::uint64_t* revision) const
{
    const std::lock_guard<std::mutex> lock(mutex);
    if (revision != nullptr)
        *revision = current.load()->revision;
    return current.load()->mappings;
}

RoutingState MappingStore::copyState() const
{
    const std::lock_guard<std::mutex> lock(mutex);
    return *current.load();
}

void MappingStore::replaceState(std::vector<NoteMapping> mappings, const MappingState::Settings& settings)
{
    const std::lock_guard<std::mutex> lock(mutex);
    auto next = std::make_unique<RoutingState>(*current.load());
    next->mappings = std::move(mappings);
    next->latchEnabled = settings.latchEnabled;
    next->monitorEnabled = settings.monitorEnabled;
    next->inputMonitorEnabled = settings.inputMonitorEnabled;
    ++next->panicGeneration;
    publish(std::move(next));
}

void MappingStore::setMonitorEnabled(bool enabled)
{
    const std::lock_guard<std::mutex> lock(mutex);
    if (current.load()->monitorEnabled == enabled)
        return;
    auto next = std::make_unique<RoutingState>(*current.load());
    next->monitorEnabled = enabled;
    publish(std::move(next));
}

void MappingStore::setInputMonitorEnabled(bool enabled)
{
    const std::lock_guard<std::mutex> lock(mutex);
    if (current.load()->inputMonitorEnabled == enabled)
        return;
    auto next = std::make_unique<RoutingState>(*current.load());
    next->inputMonitorEnabled = enabled;
    ++next->panicGeneration;
    publish(std::move(next));
}

void MappingStore::setLatchEnabled(bool enabled)
{
    const std::lock_guard<std::mutex> lock(mutex);
    if (current.load()->latchEnabled == enabled)
        return;
    auto next = std::make_unique<RoutingState>(*current.load());
    next->latchEnabled = enabled;
    ++next->panicGeneration;
    publish(std::move(next));
}

void MappingStore::replaceMappings(std::vector<NoteMapping> mappings)
{
    const std::lock_guard<std::mutex> lock(mutex);
    auto next = std::make_unique<RoutingState>(*current.load());
    next->mappings = std::move(mappings);
    ++next->panicGeneration;
    publish(std::move(next));
}

bool MappingStore::replaceMappingsIfRevision(std::vector<NoteMapping> mappings, std::uint64_t expectedRevision)
{
    const std::lock_guard<std::mutex> lock(mutex);
    if (currentRevision.load() != expectedRevision)
        return false;
    auto next = std::make_unique<RoutingState>(*current.load());
    next->mappings = std::move(mappings);
    ++next->panicGeneration;
    publish(std::move(next));
    return true;
}

bool MappingStore::beginEditing(std::uint64_t expectedRevision, std::uint64_t& editingRevision)
{
    const std::lock_guard<std::mutex> lock(mutex);
    if (currentRevision.load() != expectedRevision)
        return false;
    if (! current.load()->editing)
    {
        auto next = std::make_unique<RoutingState>(*current.load());
        next->editing = true;
        ++next->panicGeneration;
        publish(std::move(next));
    }
    editingRevision = currentRevision.load();
    return true;
}

void MappingStore::setEditing(bool editing)
{
    const std::lock_guard<std::mutex> lock(mutex);
    if (current.load()->editing == editing)
        return;
    auto next = std::make_unique<RoutingState>(*current.load());
    next->editing = editing;
    if (editing)
        ++next->panicGeneration;
    publish(std::move(next));
}

std::uint64_t MappingStore::revision() const noexcept
{
    return currentRevision.load();
}

const RoutingState& MappingStore::acquire() noexcept
{
    // The audio thread publishes a hazard before checking that the snapshot is still current.
    const RoutingState* snapshot;
    do
    {
        snapshot = current.load();
        reader.store(snapshot);
    }
    while (snapshot != current.load());
    return *snapshot;
}

void MappingStore::release() noexcept
{
    reader.store(nullptr);
}

void MappingStore::publish(std::unique_ptr<RoutingState> next)
{
    next->revision = currentRevision.load() + 1;
    auto* published = next.get();
    snapshots.push_back(std::move(next));
    current.store(published);
    currentRevision.store(published->revision);
    const auto* inUse = reader.load();
    snapshots.erase(std::remove_if(snapshots.begin(), snapshots.end(),
                                   [published, inUse](const auto& snapshot)
                                   {
                                       return snapshot.get() != published && snapshot.get() != inUse;
                                   }),
                    snapshots.end());
}
