#include <memory>
#include <string>

#include "TestFramework.hpp"
#include "sensor/HashStorage.hpp"
#include "sensor/StorageFactory.hpp"
#include "sensor/TreeStorage.hpp"

using sensor::HashStorage;
using sensor::SensorData;
using sensor::SensorRecord;
using sensor::StorageFactory;
using sensor::StorageKind;
using sensor::TreeStorage;

namespace {
sensor::SensorRecord rec(int id) {
    return sensor::SensorRecord{id, "Capteur", "Zone-A", "Radar",
                                sensor::SensorData{10.0, 20.0, 30.0}, true};
}
} // namespace

SENSOR_TEST_CASE(StorageFactory_CreatesTreeStorage) {
    const std::unique_ptr<sensor::IStorage> storage = StorageFactory::create(StorageKind::Tree);

    CHECK(storage != nullptr);
    CHECK(dynamic_cast<TreeStorage*>(storage.get()) != nullptr);

    CHECK(storage->put(1, rec(1)));
    CHECK(storage->contains(1));
    CHECK_EQ(storage->size(), std::size_t{1});
}

SENSOR_TEST_CASE(StorageFactory_CreatesHashStorage) {
    const std::unique_ptr<sensor::IStorage> storage = StorageFactory::create(StorageKind::Hash);

    CHECK(storage != nullptr);
    CHECK(dynamic_cast<HashStorage*>(storage.get()) != nullptr);

    CHECK(storage->put(2, rec(2)));
    CHECK(storage->contains(2));
    CHECK_EQ(storage->size(), std::size_t{1});
}

SENSOR_TEST_CASE(StorageFactory_ReturnsIndependentInstances) {
    const std::unique_ptr<sensor::IStorage> first = StorageFactory::create(StorageKind::Tree);
    const std::unique_ptr<sensor::IStorage> second = StorageFactory::create(StorageKind::Tree);

    CHECK(first != nullptr);
    CHECK(second != nullptr);
    CHECK(first.get() != second.get());

    CHECK(first->put(1, rec(1)));

    CHECK(first->contains(1));
    CHECK(!second->contains(1));
    CHECK_EQ(first->size(), std::size_t{1});
    CHECK_EQ(second->size(), std::size_t{0});
}

SENSOR_TEST_CASE(StorageFactory_CreatesHybridStorage) {
    const std::unique_ptr<sensor::IStorage> storage = StorageFactory::create(StorageKind::Hybrid);

    CHECK(storage != nullptr);
    CHECK(storage->put(1, rec(1)));
    CHECK(storage->contains(1));
    CHECK(storage->validate());
}
