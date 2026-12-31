#include "sensor/StorageEngine.hpp"

#include <stdexcept>

namespace sensor {

StorageEngine::StorageEngine()
    : storage_(StorageFactory::create(StorageKind::Tree)) {}

StorageEngine::StorageEngine(StorageKind kind)
    : storage_(StorageFactory::create(kind)) {}

StorageEngine::StorageEngine(std::unique_ptr<IStorage> storage)
    : storage_(std::move(storage)) {
    if (storage_ == nullptr) {
        throw std::invalid_argument("StorageEngine: stockage nul");
    }
}

void StorageEngine::setStorage(std::unique_ptr<IStorage> storage) {
    if (storage == nullptr) {
        throw std::invalid_argument("StorageEngine: stockage nul");
    }
    storage_ = std::move(storage);
}

void StorageEngine::setStorage(StorageKind kind) {
    storage_ = StorageFactory::create(kind);
}

bool StorageEngine::put(int id, const SensorRecord& record) {
    return storage_->put(id, record);
}

bool StorageEngine::addRecord(int id, const SensorRecord& record) {
    if (storage_->contains(id)) {
        return false;
    }
    return storage_->put(id, record);
}

bool StorageEngine::updateRecord(int id, const SensorRecord& record) {
    if (!storage_->contains(id)) {
        return false;
    }
    return storage_->put(id, record);
}

std::optional<SensorRecord> StorageEngine::get(int id) const {
    return storage_->get(id);
}

bool StorageEngine::erase(int id) {
    return storage_->erase(id);
}

bool StorageEngine::contains(int id) const {
    return storage_->contains(id);
}

std::size_t StorageEngine::size() const {
    return storage_->size();
}

void StorageEngine::clear() {
    storage_->clear();
}

std::vector<int> StorageEngine::range(int low, int high) const {
    return storage_->range(low, high);
}

std::vector<int> StorageEngine::keys() const {
    return storage_->keys();
}

bool StorageEngine::validate() const {
    return storage_->validate();
}

IStorage* StorageEngine::storage() noexcept {
    return storage_.get();
}

const IStorage* StorageEngine::storage() const noexcept {
    return storage_.get();
}

} // namespace sensor
