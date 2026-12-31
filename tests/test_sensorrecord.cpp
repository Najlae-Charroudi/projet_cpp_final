#include <string>
#include <vector>

#include "TestFramework.hpp"
#include "sensor/SensorRecord.hpp"

using sensor::SensorData;
using sensor::SensorRecord;

namespace {
SensorRecord makeRecord(int id, bool active = true) {
    return SensorRecord{id, "Capteur-" + std::to_string(id), "Zone-A", "Temperature",
                        SensorData{42.5, 120.0, 55.0}, active};
}
} // namespace

SENSOR_TEST_CASE(SensorRecord_CreatesCompleteSensor) {
    const auto record = makeRecord(12, false);

    CHECK_EQ(record.id, 12);
    CHECK_EQ(record.name, std::string("Capteur-12"));
    CHECK_EQ(record.location, std::string("Zone-A"));
    CHECK_EQ(record.type, std::string("Temperature"));
    CHECK(record.measurement == SensorData{42.5, 120.0, 55.0});
    CHECK(!record.active);
    CHECK(record.isValid());
}

SENSOR_TEST_CASE(SensorRecord_ValidatesMeasurementWithAdvancedRules) {
    auto record = makeRecord(1);
    CHECK(record.isValid());

    record.measurement.speed = 400.001;
    CHECK(!record.isValid());

    record.measurement.speed = 400.0;
    record.measurement.flow = 10000.001;
    CHECK(!record.isValid());

    record.measurement.flow = 10000.0;
    record.measurement.occupancy = 100.001;
    CHECK(!record.isValid());

    record.measurement.occupancy = 100.0;
    CHECK(record.isValid());
}

SENSOR_TEST_CASE(SensorRecord_AcceptsEmptyMetadataButRequiresValidMeasurement) {
    SensorRecord record{};
    CHECK(record.isValid());

    record.measurement = SensorData{500.0, 100.0, 50.0};
    CHECK(!record.isValid());
}
