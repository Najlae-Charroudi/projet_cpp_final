#pragma once

#include <map>
#include <memory>
#include <unordered_map>

#include "sensor/IStorage.hpp"

namespace sensor {

// Strategie hybride : index ordonne + index hache qui referencent les memes objets.
// La propriete des SensorRecord est unique (unique_ptr dans l'index ordonne).
class HybridStorage : public IStorage {
public:
    HybridStorage() = default;

    bool put(int id, const SensorRecord& record) override;
    [[nodiscard]] std::optional<SensorRecord> get(int id) const override;
    bool erase(int id) override;

    [[nodiscard]] bool contains(int id) const override;
    [[nodiscard]] std::size_t size() const noexcept override;
    void clear() noexcept override;

    [[nodiscard]] std::vector<int> range(int low, int high) const override;
    [[nodiscard]] std::vector<int> keys() const override;
    [[nodiscard]] bool validate() const override;

protected:
    // Point d'injection pour les tests : permet de simuler une exception.
    virtual void onBeforeHashInsert(int id);

private:
    std::map<int, std::unique_ptr<SensorRecord>> orderedOwner_;
    std::unordered_map<int, SensorRecord*> hashIndex_;
};

} // namespace sensor
