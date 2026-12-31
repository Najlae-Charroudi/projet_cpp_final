#include "sensor/InstrumentedStorage.hpp"

#include <stdexcept>
#include <type_traits>
#include <utility>

namespace sensor {

InstrumentedStorage::InstrumentedStorage(std::unique_ptr<IStorage> inner)
    : inner_(std::move(inner)) {
    if (inner_ == nullptr) {
        throw std::invalid_argument("InstrumentedStorage: stockage interne nul");
    }
}

template <typename Func>
auto InstrumentedStorage::measure(std::uint64_t& counter, Func&& func) const -> decltype(func()) {
    const auto start = std::chrono::steady_clock::now();
    if constexpr (std::is_void_v<decltype(func())>) {
        func();
        const auto end = std::chrono::steady_clock::now();
        ++counter;
        ++metrics_.totalOperations;
        metrics_.totalDurationNs += static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count());
        return;
    } else {
        auto result = func();
        const auto end = std::chrono::steady_clock::now();
        ++counter;
        ++metrics_.totalOperations;
        metrics_.totalDurationNs += static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count());
        return result;
    }
}

bool InstrumentedStorage::put(int id, const SensorRecord& record) {
    return measure(metrics_.putCount, [&]() { return inner_->put(id, record); });
}

std::optional<SensorRecord> InstrumentedStorage::get(int id) const {
    return measure(metrics_.getCount, [&]() { return inner_->get(id); });
}

bool InstrumentedStorage::erase(int id) {
    return measure(metrics_.eraseCount, [&]() { return inner_->erase(id); });
}

bool InstrumentedStorage::contains(int id) const {
    return inner_->contains(id);
}

std::size_t InstrumentedStorage::size() const noexcept {
    return inner_->size();
}

void InstrumentedStorage::clear() noexcept {
    inner_->clear();
}

std::vector<int> InstrumentedStorage::range(int low, int high) const {
    return measure(metrics_.rangeCount, [&]() { return inner_->range(low, high); });
}

std::vector<int> InstrumentedStorage::keys() const {
    return measure(metrics_.keysCount, [&]() { return inner_->keys(); });
}

bool InstrumentedStorage::validate() const {
    return inner_->validate();
}

const StorageMetrics& InstrumentedStorage::metrics() const noexcept {
    return metrics_;
}

void InstrumentedStorage::resetMetrics() noexcept {
    metrics_ = StorageMetrics{};
}

} // namespace sensor
