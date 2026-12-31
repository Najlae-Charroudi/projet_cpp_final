#include <limits>

#include "TestFramework.hpp"
#include "sensor/SensorData.hpp"

using sensor::SensorData;

SENSOR_TEST_CASE(SensorData_AcceptsValidData) {
    CHECK(SensorData{42.5, 120.0, 55.0}.isValid());
    CHECK(SensorData{200.0, 5000.0, 50.0}.isValid());
    CHECK(SensorData{0.5, 0.5, 0.5}.isValid());
}

SENSOR_TEST_CASE(SensorData_AcceptsMinimumValues) {
    CHECK(SensorData{
              SensorData::minSpeed,
              SensorData::minFlow,
              SensorData::minOccupancy}
              .isValid());
}

SENSOR_TEST_CASE(SensorData_AcceptsMaximumValues) {
    CHECK(SensorData{
              SensorData::maxSpeed,
              SensorData::maxFlow,
              SensorData::maxOccupancy}
              .isValid());
}

SENSOR_TEST_CASE(SensorData_RejectsBelowMinimum) {
    CHECK(!SensorData{-0.001, 100.0, 50.0}.isValid());
    CHECK(!SensorData{100.0, -0.001, 50.0}.isValid());
    CHECK(!SensorData{100.0, 100.0, -0.001}.isValid());
}

SENSOR_TEST_CASE(SensorData_RejectsAboveMaximum) {
    CHECK(!SensorData{400.001, 100.0, 50.0}.isValid());
    CHECK(!SensorData{100.0, 10000.001, 50.0}.isValid());
    CHECK(!SensorData{100.0, 100.0, 100.001}.isValid());
}

SENSOR_TEST_CASE(SensorData_RejectsNaN) {
    const double nan = std::numeric_limits<double>::quiet_NaN();

    CHECK(!SensorData{nan, 100.0, 50.0}.isValid());
    CHECK(!SensorData{100.0, nan, 50.0}.isValid());
    CHECK(!SensorData{100.0, 100.0, nan}.isValid());
    CHECK(!SensorData{nan, nan, nan}.isValid());
}

SENSOR_TEST_CASE(SensorData_RejectsInfinity) {
    const double plusInfinity = std::numeric_limits<double>::infinity();
    const double minusInfinity = -std::numeric_limits<double>::infinity();

    CHECK(!SensorData{plusInfinity, 100.0, 50.0}.isValid());
    CHECK(!SensorData{minusInfinity, 100.0, 50.0}.isValid());
    CHECK(!SensorData{100.0, plusInfinity, 50.0}.isValid());
    CHECK(!SensorData{100.0, minusInfinity, 50.0}.isValid());
    CHECK(!SensorData{100.0, 100.0, plusInfinity}.isValid());
    CHECK(!SensorData{100.0, 100.0, minusInfinity}.isValid());
}
