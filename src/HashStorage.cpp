#include "sensor/HashStorage.hpp"

#include <algorithm>

namespace sensor {

bool HashStorage::put(int id, const SensorRecord& record) {
    if (!record.isValid()) {
        return false;
    }

    auto stored = record;
    stored.id = id;
    data_[id] = stored;
    return true;
}

std::optional<SensorRecord> HashStorage::get(int id) const {
    const auto it = data_.find(id);
    if (it == data_.end()) {
        return std::nullopt;
    }
    return it->second;
}

bool HashStorage::erase(int id) {
    return data_.erase(id) > 0;
}

bool HashStorage::contains(int id) const {
    return data_.contains(id);
}

std::size_t HashStorage::size() const noexcept {
    return data_.size();
}

void HashStorage::clear() noexcept {
    data_.clear();
}

std::vector<int> HashStorage::range(int low, int high) const {
    std::vector<int> result;
    if (low > high) {
        return result;
    }

    result.reserve(data_.size());
    for (const auto& [id, record] : data_) {
        (void)record;
        if (id >= low && id <= high) {
            result.push_back(id);
        }
    }

    std::sort(result.begin(), result.end());
    return result;
}

std::vector<int> HashStorage::keys() const {
    std::vector<int> result;
    result.reserve(data_.size());

    for (const auto& [id, record] : data_) {
        (void)record;
        result.push_back(id);
    }

    std::sort(result.begin(), result.end());
    return result;
}

bool HashStorage::validate() const {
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
