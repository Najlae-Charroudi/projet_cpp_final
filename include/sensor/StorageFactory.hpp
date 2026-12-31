#pragma once

#include <memory>

#include "sensor/IStorage.hpp"

namespace sensor {

// Choix explicite de la strategie de stockage.
enum class StorageKind {
    Tree,
    Hash,
    Hybrid
};

// Factory centralisee : la propriete du moteur est explicite et portee par unique_ptr.
class StorageFactory {
public:
    [[nodiscard]] static std::unique_ptr<IStorage> create(StorageKind kind);
};

} // namespace sensor
