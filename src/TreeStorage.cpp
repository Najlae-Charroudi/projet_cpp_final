#include "sensor/TreeStorage.hpp"

#include <algorithm>

namespace sensor {

bool TreeStorage::put(int id, const SensorRecord& record) {
    if (!record.isValid()) {
        return false;
    }

    auto stored = record;
    stored.id = id;
    data_[id] = stored;
    return true;
}

std::optional<SensorRecord> TreeStorage::get(int id) const {
    const auto it = data_.find(id);
    if (it == data_.end()) {
        return std::nullopt;
    }
    return it->second;
}

bool TreeStorage::erase(int id) {
    return data_.erase(id) > 0;
}

bool TreeStorage::contains(int id) const {
    return data_.contains(id);
}

std::size_t TreeStorage::size() const noexcept {
    return data_.size();
}

void TreeStorage::clear() noexcept {
    data_.clear();
}

std::vector<int> TreeStorage::range(int low, int high) const {
    std::vector<int> result;
    if (low > high) {
        return result;
    }

    for (auto it = data_.lower_bound(low); it != data_.end() && it->first <= high; ++it) {
        result.push_back(it->first);
    }
    return result;
}

std::vector<int> TreeStorage::keys() const {
    std::vector<int> result;
    result.reserve(data_.size());

    for (const auto& [id, record] : data_) {
        (void)record;
        result.push_back(id);
    }
    return result;
}

bool TreeStorage::validate() const {
    const auto allKeys = keys();

    if (!std::is_sorted(allKeys.begin(), allKeys.end())) {
        return false;
    }
    if (std::adjacent_find(allKeys.begin(), allKeys.end()) != allKeys.end()) {
        return false;
    }

    for (int id : allKeys) {
        const auto it = data_.find(id);
        if (it == data_.end()) {
            return false;
        }
        if (it->first != id || it->second.id != id) {
            return false;
        }
        if (!it->second.isValid()) {
            return false;
        }
    }

    return data_.size() == allKeys.size();
}

} // namespace sensor
