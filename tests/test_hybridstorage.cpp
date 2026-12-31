#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

#include "TestFramework.hpp"
#include "sensor/HybridStorage.hpp"

using sensor::HybridStorage;
using sensor::SensorData;
using sensor::SensorRecord;

namespace {
sensor::SensorRecord rec(int id, double speed = 42.5, double flow = 120.0, double occupancy = 55.0,
                         bool active = true,
                         std::string name = {}, std::string location = "Zone-A", std::string type = "Radar") {
    if (name.empty()) name = "Capteur";
    return sensor::SensorRecord{id, name, location, type, sensor::SensorData{speed, flow, occupancy}, active};
}
const SensorRecord sampleLow = rec(10, 42.5, 120.0, 55.0);
const SensorRecord sampleMid = rec(20, 88.0, 250.5, 72.0);
const SensorRecord sampleHigh = rec(30, 15.0, 80.0, 30.0);

class FailingHybridStorage : public HybridStorage {
public:
    explicit FailingHybridStorage(int failOnId) : failOnId_(failOnId) {}

protected:
    void onBeforeHashInsert(int id) override {
        if (id == failOnId_) {
            throw std::runtime_error("injection d'exception avant insertion hachee");
        }
    }

private:
    int failOnId_;
};

} // namespace

SENSOR_TEST_CASE(HybridStorage_StartsEmpty) {
    HybridStorage storage;

    CHECK_EQ(storage.size(), std::size_t{0});
    CHECK(storage.keys().empty());
    CHECK(storage.range(0, 100).empty());
    CHECK(!storage.contains(1));
    CHECK(!storage.get(1).has_value());
    CHECK(storage.validate());
}

SENSOR_TEST_CASE(HybridStorage_PutGetAndOrderedKeys) {
    HybridStorage storage;

    CHECK(storage.put(30, sampleHigh));
    CHECK(storage.put(10, sampleLow));
    CHECK(storage.put(20, sampleMid));

    CHECK_EQ(storage.size(), std::size_t{3});
    CHECK(storage.keys() == std::vector<int>{10, 20, 30});
    CHECK(storage.range(10, 20) == std::vector<int>{10, 20});
    CHECK(storage.get(20).has_value());
    CHECK(storage.get(20).value() == sampleMid);
    CHECK(storage.validate());
}

SENSOR_TEST_CASE(HybridStorage_ReplaceKeepsSingleObject) {
    HybridStorage storage;
    CHECK(storage.put(1, sampleLow));
    CHECK(storage.put(1, sampleMid));

    CHECK_EQ(storage.size(), std::size_t{1});
    CHECK(storage.get(1).value() == rec(1, 88.0, 250.5, 72.0));
    CHECK(storage.keys() == std::vector<int>{1});
    CHECK(storage.validate());
}

SENSOR_TEST_CASE(HybridStorage_EraseAndClear) {
    HybridStorage storage;
    CHECK(storage.put(1, sampleLow));
    CHECK(storage.put(2, sampleMid));
    CHECK(storage.erase(1));

    CHECK(!storage.contains(1));
    CHECK(storage.contains(2));
    CHECK_EQ(storage.size(), std::size_t{1});
    CHECK(storage.validate());

    storage.clear();
    CHECK_EQ(storage.size(), std::size_t{0});
    CHECK(storage.keys().empty());
    CHECK(storage.validate());
}

SENSOR_TEST_CASE(HybridStorage_RejectsInvalidWithoutInsertion) {
    HybridStorage storage;

    CHECK(!storage.put(1, rec(1, 500.0, 1.0, 1.0)));
    CHECK_EQ(storage.size(), std::size_t{0});
    CHECK(!storage.contains(1));
    CHECK(storage.validate());
}

SENSOR_TEST_CASE(HybridStorage_RollbackOnInjectedException) {
    FailingHybridStorage storage(42);

    CHECK(storage.put(1, sampleLow));
    bool threw = false;
    try {
        storage.put(42, sampleMid);
    } catch (const std::runtime_error&) {
        threw = true;
    }

    CHECK(threw);
    CHECK_EQ(storage.size(), std::size_t{1});
    CHECK(storage.contains(1));
    CHECK(!storage.contains(42));
    CHECK(storage.keys() == std::vector<int>{1});
    CHECK(storage.validate());
}
