#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "sensor/SensorRecord.hpp"

namespace sensor {

// Contrat commun a toutes les strategies de stockage.
// La cle est un identifiant entier unique ; les enregistrements sont copies dans le stockage.
class IStorage {
public:
    virtual ~IStorage() = default;

    IStorage(const IStorage&) = delete;
    IStorage& operator=(const IStorage&) = delete;
    IStorage(IStorage&&) = delete;
    IStorage& operator=(IStorage&&) = delete;

    // Insere ou remplace l'enregistrement. Retourne false si les donnees sont invalides.
    virtual bool put(int id, const SensorRecord& record) = 0;

    // Recherche exacte. Retourne std::nullopt si la cle est absente.
    virtual std::optional<SensorRecord> get(int id) const = 0;

    // Supprime une cle. Retourne false si la cle est absente.
    virtual bool erase(int id) = 0;

    [[nodiscard]] virtual bool contains(int id) const = 0;
    [[nodiscard]] virtual std::size_t size() const noexcept = 0;
    virtual void clear() noexcept = 0;

    // Retourne les cles de l'intervalle inclusif [low, high], dans l'ordre croissant.
    [[nodiscard]] virtual std::vector<int> range(int low, int high) const = 0;

    // Retourne toutes les cles dans l'ordre croissant.
    [[nodiscard]] virtual std::vector<int> keys() const = 0;

    // Verifie la coherence interne du stockage.
    [[nodiscard]] virtual bool validate() const = 0;

protected:
    IStorage() = default;
};

} // namespace sensor
