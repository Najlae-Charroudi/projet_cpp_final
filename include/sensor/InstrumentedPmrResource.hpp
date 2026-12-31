#pragma once

#include <cstddef>
#include <cstdint>
#include <memory_resource>

namespace sensor {

// Ressource PMR instrumentee : compte les allocations/desallocations observees.
class InstrumentedPmrResource : public std::pmr::memory_resource {
public:
    struct Stats {
        // Vues par cette ressource instrumentee (allocations vues par le conteneur).
        std::uint64_t allocationCount{0};
        std::uint64_t deallocationCount{0};
        std::uint64_t bytesAllocated{0};
        std::uint64_t bytesDeallocated{0};
        std::uint64_t currentBytes{0};

        // Compteurs amont (upstream) : remplis quand cette ressource enveloppe
        // un pool / buffer dont l'amont est lui-meme instrumente.
        std::uint64_t upstreamAllocationCount{0};
        std::uint64_t upstreamDeallocationCount{0};
        std::uint64_t upstreamBytesAllocated{0};
        std::uint64_t upstreamBytesDeallocated{0};
    };

    explicit InstrumentedPmrResource(std::pmr::memory_resource* upstream =
                                         std::pmr::get_default_resource()) noexcept;

    [[nodiscard]] const Stats& stats() const noexcept;
    void resetStats() noexcept;

    // Copie les stats d'une ressource amont instrumentee dans les champs upstream_*.
    void takeUpstreamStatsFrom(const InstrumentedPmrResource& upstream) noexcept;

protected:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override;
    void do_deallocate(void* p, std::size_t bytes, std::size_t alignment) override;
    [[nodiscard]] bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override;

private:
    std::pmr::memory_resource* upstream_;
    Stats stats_;
};

} // namespace sensor
