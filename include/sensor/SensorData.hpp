#pragma once

#include <cmath>

namespace sensor {

// Mesures d'un capteur, telles que definies par le cahier des charges avance.
// Les plages de validite sont exprimees dans les unites du domaine :
// - speed     : km/h
// - flow      : m3/h
// - occupancy : %
struct SensorData {
    double speed{};
    double flow{};
    double occupancy{};

    static constexpr double minSpeed = 0.0;
    static constexpr double maxSpeed = 400.0;
    static constexpr double minFlow = 0.0;
    static constexpr double maxFlow = 10000.0;
    static constexpr double minOccupancy = 0.0;
    static constexpr double maxOccupancy = 100.0;

    [[nodiscard]] bool isValid() const noexcept {
        return std::isfinite(speed) && speed >= minSpeed && speed <= maxSpeed
            && std::isfinite(flow) && flow >= minFlow && flow <= maxFlow
            && std::isfinite(occupancy) && occupancy >= minOccupancy
            && occupancy <= maxOccupancy;
    }

    [[nodiscard]] bool operator==(const SensorData&) const noexcept = default;
};

} // namespace sensor
