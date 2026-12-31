#pragma once

#include <unordered_map>

#include "sensor/IStorage.hpp"

namespace sensor {

// Strategie de stockage fondee sur std::unordered_map.
class HashStorage : public IStorage {
public:
    HashStorage() = default;

    bool put(int id, const SensorRecord& record) override;
    [[nodiscard]] std::optional<SensorRecord> get(int id) const override;
    bool erase(int id) override;

    [[nodiscard]] bool contains(int id) const override;
    [[nodiscard]] std::size_t size() const noexcept override;
    void clear() noexcept override;

    [[nodiscard]] std::vector<int> range(int low, int high) const override;
    [[nodiscard]] std::vector<int> keys() const override;
    [[nodiscard]] bool validate() const override;

private:
    std::unordered_map<int, SensorRecord> data_;
};

} // namespace sensor
