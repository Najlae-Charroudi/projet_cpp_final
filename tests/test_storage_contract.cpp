#include <memory>
#include <string>
#include <vector>

#include "TestFramework.hpp"
#include "sensor/HashStorage.hpp"
#include "sensor/HybridStorage.hpp"
#include "sensor/TreeStorage.hpp"

using sensor::HashStorage;
using sensor::SensorData;
using sensor::SensorRecord;
using sensor::TreeStorage;

namespace {
sensor::SensorRecord rec(int id, double speed = 42.5, double flow = 120.0, double occupancy = 55.0,
                         bool active = true,
                         std::string name = {}, std::string location = "Zone-A", std::string type = "Radar") {
    if (name.empty()) name = "Capteur";
    return sensor::SensorRecord{id, name, location, type, sensor::SensorData{speed, flow, occupancy}, active};
}

void checkCommonContract(sensor::IStorage& storage) {
    CHECK_EQ(storage.size(), std::size_t{0});
    CHECK(storage.keys().empty());

    CHECK(storage.put(30, rec(30, 15.0, 80.0, 30.0)));
    CHECK(storage.put(10, rec(10, 42.5, 120.0, 55.0)));
    CHECK(storage.put(20, rec(20, 88.0, 250.5, 72.0)));

    CHECK_EQ(storage.size(), std::size_t{3});
    CHECK(storage.keys() == std::vector<int>{10, 20, 30});
    CHECK(storage.range(10, 20) == std::vector<int>{10, 20});

    const auto stored = storage.get(20);
    CHECK(stored.has_value());
    CHECK(stored.value() == rec(20, 88.0, 250.5, 72.0));

    CHECK(!storage.put(40, rec(40, 500.0, 100.0, 50.0)));
    CHECK_EQ(storage.size(), std::size_t{3});
    CHECK(!storage.contains(40));

    CHECK(storage.put(20, rec(20, 1.0, 2.0, 3.0, false, "Capteur-20-mod", "Zone-B", "Camera")));
    CHECK(storage.get(20).value() == rec(20, 1.0, 2.0, 3.0, false, "Capteur-20-mod", "Zone-B", "Camera"));

    CHECK(storage.erase(10));
    CHECK(!storage.erase(10));
    CHECK_EQ(storage.size(), std::size_t{2});
    CHECK(storage.keys() == std::vector<int>{20, 30});

    storage.clear();
    CHECK_EQ(storage.size(), std::size_t{0});
    CHECK(storage.keys().empty());
    CHECK(!storage.get(20).has_value());
}

} // namespace

SENSOR_TEST_CASE(StorageContract_TreeStorageMatchesCommonContract) {
    TreeStorage storage;
    checkCommonContract(storage);
}

SENSOR_TEST_CASE(StorageContract_HashStorageMatchesCommonContract) {
    HashStorage storage;
    checkCommonContract(storage);
}

SENSOR_TEST_CASE(StorageContract_TreeAndHashProduceSameObservableResults) {
    TreeStorage tree;
    HashStorage hash;

    const std::vector<int> ids{5, 2, 8, 1, 4};
    for (int id : ids) {
        const SensorRecord data = rec(id, static_cast<double>(id) * 10.0, static_cast<double>(id), 10.0);
        CHECK(tree.put(id, data));
        CHECK(hash.put(id, data));
    }

    CHECK(tree.keys() == hash.keys());
    CHECK(tree.range(2, 5) == hash.range(2, 5));
    CHECK(tree.size() == hash.size());

    for (int id : ids) {
        const auto fromTree = tree.get(id);
        const auto fromHash = hash.get(id);
        CHECK(fromTree.has_value());
        CHECK(fromHash.has_value());
        CHECK(fromTree.value() == fromHash.value());
    }

    CHECK(tree.erase(2));
    CHECK(hash.erase(2));
    CHECK(tree.keys() == hash.keys());
    CHECK(tree.range(1, 10) == hash.range(1, 10));
}

SENSOR_TEST_CASE(StorageContract_HybridStorageMatchesCommonContract) {
    sensor::HybridStorage storage;
    checkCommonContract(storage);
}
