#include "sensor/StorageFactory.hpp"

#include <stdexcept>

#include "sensor/HashStorage.hpp"
#include "sensor/HybridStorage.hpp"
#include "sensor/TreeStorage.hpp"

namespace sensor {

std::unique_ptr<IStorage> StorageFactory::create(StorageKind kind) {
    switch (kind) {
    case StorageKind::Tree:
        return std::make_unique<TreeStorage>();
    case StorageKind::Hash:
        return std::make_unique<HashStorage>();
    case StorageKind::Hybrid:
        return std::make_unique<HybridStorage>();
    }

    throw std::invalid_argument("StorageFactory: type de stockage inconnu");
}

} // namespace sensor
