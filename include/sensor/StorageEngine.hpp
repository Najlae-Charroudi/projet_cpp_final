#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

#include "sensor/IStorage.hpp"
#include "sensor/StorageFactory.hpp"

namespace sensor {

// Facade : API commune et simple pour manipuler un moteur de stockage.
class StorageEngine {
public:
    StorageEngine();
    explicit StorageEngine(StorageKind kind);
    explicit StorageEngine(std::unique_ptr<IStorage> storage);

    void setStorage(std::unique_ptr<IStorage> storage);
    void setStorage(StorageKind kind);

    bool put(int id, const SensorRecord& record);

    // Operations de supervision : l'ajout refuse un ID deja utilise,
    // la modification conserve l'ID d'origine.
    bool addRecord(int id, const SensorRecord& record);
    bool updateRecord(int id, const SensorRecord& record);

    [[nodiscard]] std::optional<SensorRecord> get(int id) const;
    bool erase(int id);
    [[nodiscard]] bool contains(int id) const;
    [[nodiscard]] std::size_t size() const;
    void clear();
    [[nodiscard]] std::vector<int> range(int low, int high) const;
    [[nodiscard]] std::vector<int> keys() const;
    [[nodiscard]] bool validate() const;

    [[nodiscard]] IStorage* storage() noexcept;
    [[nodiscard]] const IStorage* storage() const noexcept;

private:
    std::unique_ptr<IStorage> storage_;
};

} // namespace sensor
