#include "sensor/InstrumentedPmrResource.hpp"

namespace sensor {

InstrumentedPmrResource::InstrumentedPmrResource(std::pmr::memory_resource* upstream) noexcept
    : upstream_(upstream == nullptr ? std::pmr::get_default_resource() : upstream) {}

const InstrumentedPmrResource::Stats& InstrumentedPmrResource::stats() const noexcept {
    return stats_;
}

void InstrumentedPmrResource::resetStats() noexcept {
    stats_ = Stats{};
}

void InstrumentedPmrResource::takeUpstreamStatsFrom(const InstrumentedPmrResource& upstream) noexcept {
    const auto& s = upstream.stats_;
    stats_.upstreamAllocationCount = s.allocationCount;
    stats_.upstreamDeallocationCount = s.deallocationCount;
    stats_.upstreamBytesAllocated = s.bytesAllocated;
    stats_.upstreamBytesDeallocated = s.bytesDeallocated;
}

void* InstrumentedPmrResource::do_allocate(std::size_t bytes, std::size_t alignment) {
    void* ptr = upstream_->allocate(bytes, alignment);
    ++stats_.allocationCount;
    stats_.bytesAllocated += static_cast<std::uint64_t>(bytes);
    stats_.currentBytes += static_cast<std::uint64_t>(bytes);
    return ptr;
}

void InstrumentedPmrResource::do_deallocate(void* p, std::size_t bytes, std::size_t alignment) {
    upstream_->deallocate(p, bytes, alignment);
    ++stats_.deallocationCount;
    stats_.bytesDeallocated += static_cast<std::uint64_t>(bytes);
    if (stats_.currentBytes >= bytes) {
        stats_.currentBytes -= static_cast<std::uint64_t>(bytes);
    } else {
        stats_.currentBytes = 0;
    }
}

bool InstrumentedPmrResource::do_is_equal(
    const std::pmr::memory_resource& other) const noexcept {
    return this == &other;
}

} // namespace sensor
