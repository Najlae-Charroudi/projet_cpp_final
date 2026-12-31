#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include "sensor/IStorage.hpp"

namespace sensor {

struct StorageMetrics {
    std::uint64_t putCount{0};
    std::uint64_t getCount{0};
    std::uint64_t eraseCount{0};
    std::uint64_t rangeCount{0};
    std::uint64_t keysCount{0};
    std::uint64_t totalOperations{0};
    std::uint64_t totalDurationNs{0};
};

// Decorator : ajoute des compteurs et une mesure de duree sans changer la logique metier.
class InstrumentedStorage final : public IStorage {
public:
    explicit InstrumentedStorage(std::unique_ptr<IStorage> inner);

    bool put(int id, const SensorRecord& record) override;
    [[nodiscard]] std::optional<SensorRecord> get(int id) const override;
    bool erase(int id) override;

    [[nodiscard]] bool contains(int id) const override;
    [[nodiscard]] std::size_t size() const noexcept override;
    void clear() noexcept override;

    [[nodiscard]] std::vector<int> range(int low, int high) const override;
    [[nodiscard]] std::vector<int> keys() const override;
    [[nodiscard]] bool validate() const override;

    [[nodiscard]] const StorageMetrics& metrics() const noexcept;
    void resetMetrics() noexcept;

private:
    template <typename Func>
    auto measure(std::uint64_t& counter, Func&& func) const -> decltype(func());

    std::unique_ptr<IStorage> inner_;
    mutable StorageMetrics metrics_;
};

} // namespace sensor
