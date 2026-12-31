#include <memory>
#include <string>

#include "TestFramework.hpp"
#include "sensor/InstrumentedStorage.hpp"
#include "sensor/StorageEngine.hpp"
#include "sensor/TreeStorage.hpp"

using sensor::InstrumentedStorage;
using sensor::SensorData;
using sensor::StorageEngine;
using sensor::StorageKind;
using sensor::TreeStorage;

namespace {
sensor::SensorRecord rec(int id) {
    return sensor::SensorRecord{id, "Capteur", "Zone-A", "Radar",
                                sensor::SensorData{10.0, 20.0, 30.0}, true};
}
} // namespace

SENSOR_TEST_CASE(StorageEngine_DefaultUsesWorkingStorage) {
    StorageEngine engine;

    CHECK(engine.put(1, rec(1)));
    CHECK(engine.contains(1));
    CHECK_EQ(engine.size(), std::size_t{1});
    CHECK(engine.validate());
}

SENSOR_TEST_CASE(StorageEngine_CanUseInstrumentedDecorator) {
    auto decorated = std::make_unique<InstrumentedStorage>(std::make_unique<TreeStorage>());
    auto* decoratedPtr = decorated.get();
    StorageEngine engine(std::move(decorated));

    CHECK(engine.put(5, rec(5)));
    CHECK(engine.get(5).has_value());
    CHECK(engine.range(1, 10) == std::vector<int>{5});
    CHECK(engine.keys() == std::vector<int>{5});

    const auto& metrics = decoratedPtr->metrics();
    CHECK_EQ(metrics.putCount, std::uint64_t{1});
    CHECK_EQ(metrics.getCount, std::uint64_t{1});
    CHECK_EQ(metrics.rangeCount, std::uint64_t{1});
    CHECK_EQ(metrics.keysCount, std::uint64_t{1});
    CHECK(metrics.totalDurationNs > 0);
}
