#include <cstddef>
#include <limits>
#include <string>
#include <vector>

#include "TestFramework.hpp"
#include "sensor/MapStorage.hpp"

using sensor::MapStorage;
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

void putSampleData(MapStorage& storage) {
    CHECK(storage.put(30, sampleHigh));
    CHECK(storage.put(10, sampleLow));
    CHECK(storage.put(20, sampleMid));
}

} // namespace

SENSOR_TEST_CASE(MapStorage_StartsEmpty) {
    MapStorage storage;

    CHECK_EQ(storage.size(), std::size_t{0});
    CHECK(storage.keys().empty());
    CHECK(storage.range(0, 100).empty());
    CHECK(!storage.contains(1));
    CHECK(!storage.get(1).has_value());
}

SENSOR_TEST_CASE(MapStorage_PutValidData) {
    MapStorage storage;

    CHECK(storage.put(1, sampleLow));
    CHECK_EQ(storage.size(), std::size_t{1});
    CHECK(storage.contains(1));

    const auto stored = storage.get(1);
    CHECK(stored.has_value());
    CHECK(stored.value() == rec(1, 42.5, 120.0, 55.0));
}

SENSOR_TEST_CASE(MapStorage_GetExisting) {
    MapStorage storage;
    CHECK(storage.put(7, sampleLow));
    CHECK(storage.put(8, sampleMid));

    const auto first = storage.get(7);
    const auto second = storage.get(8);

    CHECK(first.has_value());
    CHECK(first.value() == rec(7, 42.5, 120.0, 55.0));
    CHECK(second.has_value());
    CHECK(second.value() == rec(8, 88.0, 250.5, 72.0));
}

SENSOR_TEST_CASE(MapStorage_GetMissing) {
    MapStorage storage;

    CHECK(!storage.get(123).has_value());

    CHECK(storage.put(1, sampleLow));
    CHECK(!storage.get(2).has_value());
}

SENSOR_TEST_CASE(MapStorage_Contains) {
    MapStorage storage;

    CHECK(!storage.contains(10));

    CHECK(storage.put(10, sampleLow));
    CHECK(!storage.put(11, rec(11, 500.0, 100.0, 50.0)));
    CHECK(storage.contains(10));
    CHECK(!storage.contains(11));
}

SENSOR_TEST_CASE(MapStorage_EraseExisting) {
    MapStorage storage;
    CHECK(storage.put(10, sampleLow));
    CHECK(storage.put(20, sampleMid));

    CHECK(storage.erase(10));
    CHECK_EQ(storage.size(), std::size_t{1});
    CHECK(!storage.contains(10));
    CHECK(!storage.get(10).has_value());
    CHECK(storage.contains(20));
    CHECK(storage.get(20).value() == sampleMid);
}

SENSOR_TEST_CASE(MapStorage_EraseMissing) {
    MapStorage storage;
    CHECK(storage.put(10, sampleLow));

    CHECK(!storage.erase(999));
    CHECK_EQ(storage.size(), std::size_t{1});
    CHECK(storage.contains(10));
    CHECK(storage.get(10).value() == sampleLow);
}

SENSOR_TEST_CASE(MapStorage_ReplaceExisting) {
    MapStorage storage;

    CHECK(storage.put(5, sampleLow));
    CHECK_EQ(storage.size(), std::size_t{1});

    CHECK(storage.put(5, sampleMid));
    CHECK_EQ(storage.size(), std::size_t{1});

    const auto stored = storage.get(5);
    CHECK(stored.has_value());
    CHECK(stored.value() == rec(5, 88.0, 250.5, 72.0));
    CHECK(!(stored.value() == rec(5, 42.5, 120.0, 55.0)));
    CHECK(storage.keys() == std::vector<int>{5});
}

SENSOR_TEST_CASE(MapStorage_SizeTracksOperations) {
    MapStorage storage;

    CHECK_EQ(storage.size(), std::size_t{0});
    CHECK(storage.put(1, sampleLow));
    CHECK(storage.put(2, sampleMid));
    CHECK(storage.put(3, sampleHigh));
    CHECK_EQ(storage.size(), std::size_t{3});

    CHECK(storage.put(2, sampleLow));
    CHECK_EQ(storage.size(), std::size_t{3});

    CHECK(storage.erase(1));
    CHECK_EQ(storage.size(), std::size_t{2});

    storage.clear();
    CHECK_EQ(storage.size(), std::size_t{0});
}

SENSOR_TEST_CASE(MapStorage_ClearRemovesAll) {
    MapStorage storage;
    putSampleData(storage);
    CHECK_EQ(storage.size(), std::size_t{3});

    storage.clear();

    CHECK_EQ(storage.size(), std::size_t{0});
    CHECK(storage.keys().empty());
    CHECK(storage.range(0, 100).empty());
    CHECK(!storage.contains(10));
    CHECK(!storage.contains(20));
    CHECK(!storage.contains(30));
    CHECK(!storage.get(10).has_value());
}

SENSOR_TEST_CASE(MapStorage_ClearOnEmptyIsSafe) {
    MapStorage storage;

    storage.clear();

    CHECK_EQ(storage.size(), std::size_t{0});
    CHECK(storage.keys().empty());
}

SENSOR_TEST_CASE(MapStorage_KeysAscending) {
    MapStorage storage;

    CHECK(storage.put(30, sampleHigh));
    CHECK(storage.put(10, sampleLow));
    CHECK(storage.put(20, sampleMid));

    CHECK(storage.keys() == std::vector<int>{10, 20, 30});
}

SENSOR_TEST_CASE(MapStorage_RangeValid) {
    MapStorage storage;
    CHECK(storage.put(10, sampleLow));
    CHECK(storage.put(20, sampleMid));
    CHECK(storage.put(30, sampleHigh));
    CHECK(storage.put(40, sampleLow));
    CHECK(storage.put(50, sampleMid));

    CHECK(storage.range(15, 45) == std::vector<int>{20, 30, 40});
}

SENSOR_TEST_CASE(MapStorage_RangeInclusiveBounds) {
    MapStorage storage;
    CHECK(storage.put(10, sampleLow));
    CHECK(storage.put(20, sampleMid));
    CHECK(storage.put(30, sampleHigh));

    CHECK(storage.range(10, 30) == std::vector<int>{10, 20, 30});
    CHECK(storage.range(20, 20) == std::vector<int>{20});
    CHECK(storage.range(10, 10) == std::vector<int>{10});
    CHECK(storage.range(30, 30) == std::vector<int>{30});
}

SENSOR_TEST_CASE(MapStorage_RangeInverted) {
    MapStorage storage;
    CHECK(storage.put(10, sampleLow));
    CHECK(storage.put(20, sampleMid));
    CHECK(storage.put(30, sampleHigh));

    CHECK(storage.range(30, 10).empty());
    CHECK(storage.range(20, 19).empty());
}

SENSOR_TEST_CASE(MapStorage_RangeNoMatch) {
    MapStorage storage;
    CHECK(storage.put(10, sampleLow));
    CHECK(storage.put(20, sampleMid));

    CHECK(storage.range(60, 70).empty());
    CHECK(storage.range(0, 9).empty());
    CHECK(storage.range(21, 29).empty());
}

SENSOR_TEST_CASE(MapStorage_RejectsInvalidWithoutInsertion) {
    MapStorage storage;

    CHECK(!storage.put(1, rec(1, 400.001, 100.0, 50.0)));
    CHECK(!storage.put(2, rec(2, 100.0, 10000.001, 50.0)));
    CHECK(!storage.put(3, rec(3, 100.0, 100.0, 100.001)));
    CHECK(!storage.put(4, rec(4,
        std::numeric_limits<double>::quiet_NaN(), 100.0, 50.0)));

    CHECK_EQ(storage.size(), std::size_t{0});
    CHECK(storage.keys().empty());
    CHECK(storage.range(0, 10).empty());
    CHECK(!storage.contains(1));
    CHECK(!storage.contains(2));
    CHECK(!storage.contains(3));
    CHECK(!storage.contains(4));
    CHECK(!storage.get(1).has_value());
}

SENSOR_TEST_CASE(MapStorage_RejectsInvalidWithoutOverwrite) {
    MapStorage storage;
    CHECK(storage.put(4, sampleLow));

    CHECK(!storage.put(4, rec(4, 400.001, 100.0, 50.0)));
    CHECK_EQ(storage.size(), std::size_t{1});

    const auto stored = storage.get(4);
    CHECK(stored.has_value());
    CHECK(stored.value() == rec(4, 42.5, 120.0, 55.0));
}
