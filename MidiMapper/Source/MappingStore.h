#pragma once

#include "MappingState.h"
#include <atomic>
#include <memory>
#include <mutex>

struct RoutingState
{
    std::vector<NoteMapping> mappings;
    bool editing = false;
    bool latchEnabled = false;
    bool monitorEnabled = false;
    bool inputMonitorEnabled = true;
    std::uint64_t panicGeneration = 0;
    std::uint64_t revision = 0;
};

class MappingStore
{
public:
    MappingStore();
    std::vector<NoteMapping> copyMappings(std::uint64_t* revision = nullptr) const;
    RoutingState copyState() const;
    void replaceMappings(std::vector<NoteMapping> mappings);
    void replaceState(std::vector<NoteMapping> mappings, const MappingState::Settings& settings);
    void setLatchEnabled(bool enabled);
    void setMonitorEnabled(bool enabled);
    void setInputMonitorEnabled(bool enabled);
    bool replaceMappingsIfRevision(std::vector<NoteMapping> mappings, std::uint64_t expectedRevision);
    bool beginEditing(std::uint64_t expectedRevision, std::uint64_t& editingRevision);
    void setEditing(bool editing);
    std::uint64_t revision() const noexcept;

    const RoutingState& acquire() noexcept;
    void release() noexcept;

private:
    void publish(std::unique_ptr<RoutingState> next);

    mutable std::mutex mutex;
    std::vector<std::unique_ptr<RoutingState>> snapshots;
    std::atomic<const RoutingState*> current { nullptr };
    std::atomic<const RoutingState*> reader { nullptr };
    std::atomic<std::uint64_t> currentRevision { 0 };
};
