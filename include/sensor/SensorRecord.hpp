#pragma once

#include <string>

#include "sensor/SensorData.hpp"

namespace sensor {

struct SensorRecord {
    int id{};
    std::string name{};
    std::string location{};
    std::string type{};
    SensorData measurement{};
    bool active{true};

    [[nodiscard]] bool isValid() const noexcept {
        return measurement.isValid();
    }

    [[nodiscard]] bool operator==(const SensorRecord&) const = default;
};

} // namespace sensor
