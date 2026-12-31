#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "TestFramework.hpp"
#include "sensor/HybridStorage.hpp"
#include "sensor/InstrumentedStorage.hpp"
#include "sensor/StorageEngine.hpp"
#include "sensor/StorageFactory.hpp"

using sensor::InstrumentedStorage;
using sensor::SensorData;
using sensor::SensorRecord;
using sensor::StorageEngine;
using sensor::StorageFactory;
using sensor::StorageKind;

namespace {
SensorRecord makeRecord(int id, double speed = 42.5, bool active = true, std::string name = "Capteur") {
    return SensorRecord{id, name, "Zone-A", "Radar", SensorData{speed, 120.0, 55.0}, active};
}

void checkCrudContract(StorageEngine& engine) {
    CHECK(engine.addRecord(30, makeRecord(30)));
    CHECK(engine.addRecord(10, makeRecord(10)));
    CHECK(engine.addRecord(20, makeRecord(20)));

    CHECK(!engine.addRecord(10, makeRecord(10, 88.0)));

    CHECK_EQ(engine.size(), std::size_t{3});
    CHECK(engine.keys() == std::vector<int>{10, 20, 30});
    CHECK(engine.range(10, 20) == std::vector<int>{10, 20});
    CHECK(engine.validate());

    const auto found = engine.get(20);
    CHECK(found.has_value());
    CHECK_EQ(found->id, 20);
    CHECK(found->active);

    CHECK(engine.updateRecord(20, makeRecord(20, 88.0, false, "Capteur-modifie")));
    const auto updated = engine.get(20);
    CHECK(updated.has_value());
    CHECK_EQ(updated->id, 20);
    CHECK_EQ(updated->name, std::string("Capteur-modifie"));
    CHECK_EQ(updated->measurement.speed, 88.0);
    CHECK(!updated->active);
    CHECK_EQ(engine.size(), std::size_t{3});
    CHECK(engine.keys() == std::vector<int>{10, 20, 30});
    CHECK(engine.validate());

    CHECK(engine.erase(10));
    CHECK(!engine.erase(10));
    CHECK(!engine.get(10).has_value());
    CHECK(engine.keys() == std::vector<int>{20, 30});
    CHECK(engine.validate());
}
} // namespace

SENSOR_TEST_CASE(Supervision_EngineAddsRejectsDuplicateAndFindsById) {
    StorageEngine engine(StorageKind::Tree);

    CHECK(engine.addRecord(5, makeRecord(5)));
    CHECK(!engine.addRecord(5, makeRecord(5, 99.0)));
    CHECK_EQ(engine.size(), std::size_t{1});

    const auto found = engine.get(5);
    CHECK(found.has_value());
    CHECK_EQ(found->id, 5);
    CHECK_EQ(found->measurement.speed, 42.5);

    CHECK(!engine.get(6).has_value());
}

SENSOR_TEST_CASE(Supervision_UpdateKeepsIdAndChangesOtherFields) {
    StorageEngine engine(StorageKind::Hash);
    CHECK(engine.addRecord(7, makeRecord(7, 42.5, true, "Avant")));

    CHECK(engine.updateRecord(7, makeRecord(7, 88.0, false, "Apres")));

    const auto updated = engine.get(7);
    CHECK(updated.has_value());
    CHECK_EQ(updated->id, 7);
    CHECK_EQ(updated->name, std::string("Apres"));
    CHECK_EQ(updated->measurement.speed, 88.0);
    CHECK(!updated->active);
    CHECK(engine.keys() == std::vector<int>{7});
    CHECK(engine.validate());
}

SENSOR_TEST_CASE(Supervision_RemoveMissingRecordsIsReported) {
    StorageEngine engine(StorageKind::Hybrid);

    CHECK(!engine.erase(99));
    CHECK(!engine.updateRecord(99, makeRecord(99)));
    CHECK(!engine.get(99).has_value());
    CHECK(engine.validate());
}

SENSOR_TEST_CASE(Supervision_TreeStrategySupportsFullCrudContract) {
    StorageEngine engine(StorageFactory::create(StorageKind::Tree));
    checkCrudContract(engine);
}

SENSOR_TEST_CASE(Supervision_HashStrategySupportsFullCrudContract) {
    StorageEngine engine(StorageFactory::create(StorageKind::Hash));
    checkCrudContract(engine);
}

SENSOR_TEST_CASE(Supervision_HybridStrategySupportsFullCrudContract) {
    StorageEngine engine(StorageFactory::create(StorageKind::Hybrid));
    checkCrudContract(engine);
}

SENSOR_TEST_CASE(Supervision_AllStrategiesHaveSameOrderedTraversal) {
    for (StorageKind kind : {StorageKind::Tree, StorageKind::Hash, StorageKind::Hybrid}) {
        StorageEngine engine(kind);
        CHECK(engine.addRecord(50, makeRecord(50)));
        CHECK(engine.addRecord(10, makeRecord(10)));
        CHECK(engine.addRecord(30, makeRecord(30)));
        CHECK(engine.keys() == std::vector<int>{10, 30, 50});
        CHECK(engine.range(20, 40) == std::vector<int>{30});
        CHECK(engine.validate());
    }
}

SENSOR_TEST_CASE(Supervision_FactoryCreatesEveryEngineStrategy) {
    CHECK(StorageFactory::create(StorageKind::Tree) != nullptr);
    CHECK(StorageFactory::create(StorageKind::Hash) != nullptr);
    CHECK(StorageFactory::create(StorageKind::Hybrid) != nullptr);

    bool threw = false;
    try {
        (void)StorageFactory::create(static_cast<StorageKind>(999));
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

SENSOR_TEST_CASE(Supervision_DecoratorInstrumentsCrudOperations) {
    auto instrumented = std::make_unique<InstrumentedStorage>(StorageFactory::create(StorageKind::Tree));
    auto* metricsHolder = instrumented.get();
    StorageEngine engine(std::move(instrumented));

    CHECK(engine.addRecord(2, makeRecord(2)));
    CHECK(engine.get(2).has_value());
    CHECK(engine.keys() == std::vector<int>{2});
    CHECK(engine.erase(2));

    const auto& metrics = metricsHolder->metrics();
    CHECK_EQ(metrics.putCount, std::uint64_t{1});
    CHECK_EQ(metrics.getCount, std::uint64_t{1});
    CHECK_EQ(metrics.keysCount, std::uint64_t{1});
    CHECK_EQ(metrics.eraseCount, std::uint64_t{1});
    CHECK_EQ(metrics.totalOperations, std::uint64_t{4});
}

SENSOR_TEST_CASE(Supervision_HybridIndexesStayCoherentAfterCrud) {
    sensor::HybridStorage storage;
    CHECK(storage.put(2, makeRecord(2)));
    CHECK(storage.put(1, makeRecord(1)));
    CHECK(storage.put(2, makeRecord(2, 88.0, false, "Modifie")));
    CHECK(storage.validate());

    CHECK(storage.erase(1));
    CHECK(storage.put(3, makeRecord(3)));
    CHECK(storage.keys() == std::vector<int>{2, 3});
    CHECK(storage.get(2).has_value());
    CHECK(!storage.get(2)->active);
    CHECK(storage.validate());

    storage.clear();
    CHECK_EQ(storage.size(), std::size_t{0});
    CHECK(storage.validate());
}
