#include "sensor/HybridStorage.hpp"

#include <algorithm>
#include <stdexcept>

namespace sensor {

void HybridStorage::onBeforeHashInsert(int /*id*/) {
    // Point d'extension pour les tests d'injection d'exception.
}

bool HybridStorage::put(int id, const SensorRecord& record) {
    if (!record.isValid()) {
        return false;
    }

    auto stored = record;
    stored.id = id;

    const auto orderedIt = orderedOwner_.find(id);
    if (orderedIt != orderedOwner_.end()) {
        // Mise a jour : l'objet existe deja, on remplace son contenu.
        // L'adresse de l'objet ne change pas, donc l'index hache reste valide.
        *(orderedIt->second) = stored;
        return true;
    }

    // Nouvelle insertion : creation de l'objet (propriete unique).
    auto owned = std::make_unique<SensorRecord>(stored);
    SensorRecord* rawPointer = owned.get();

    // 1) Insertion dans l'index ordonne (proprietaire).
    auto [insertedIt, inserted] = orderedOwner_.emplace(id, std::move(owned));
    if (!inserted) {
        return false;
    }

    try {
        // Hook de test : permet d'injecter une exception avant l'insertion hachee.
        onBeforeHashInsert(id);

        // 2) Insertion dans l'index hache (reference non proprietaire).
        hashIndex_.emplace(id, rawPointer);
    } catch (...) {
        // Rollback : on retire l'entree de l'index ordonne pour garder la coherence.
        orderedOwner_.erase(insertedIt);
        throw;
    }

    return true;
}

std::optional<SensorRecord> HybridStorage::get(int id) const {
    const auto it = hashIndex_.find(id);
    if (it == hashIndex_.end()) {
        return std::nullopt;
    }
    return *(it->second);
}

bool HybridStorage::erase(int id) {
    const auto orderedIt = orderedOwner_.find(id);
    if (orderedIt == orderedOwner_.end()) {
        return false;
    }

    // On supprime d'abord l'index non proprietaire, puis le proprietaire.
    hashIndex_.erase(id);
    orderedOwner_.erase(orderedIt);
    return true;
}

bool HybridStorage::contains(int id) const {
    return hashIndex_.find(id) != hashIndex_.end();
}

std::size_t HybridStorage::size() const noexcept {
    return orderedOwner_.size();
}

void HybridStorage::clear() noexcept {
    // On vide l'index non proprietaire avant de detruire les objets.
    hashIndex_.clear();
    orderedOwner_.clear();
}

std::vector<int> HybridStorage::range(int low, int high) const {
    std::vector<int> result;
    if (low > high) {
        return result;
    }

    for (auto it = orderedOwner_.lower_bound(low);
         it != orderedOwner_.end() && it->first <= high;
         ++it) {
        result.push_back(it->first);
    }
    return result;
}

std::vector<int> HybridStorage::keys() const {
    std::vector<int> result;
    result.reserve(orderedOwner_.size());

    for (const auto& [id, ptr] : orderedOwner_) {
        (void)ptr;
        result.push_back(id);
    }
    return result;
}

bool HybridStorage::validate() const {
    if (orderedOwner_.size() != hashIndex_.size()) {
        return false;
    }

    for (const auto& [id, ownedPtr] : orderedOwner_) {
        if (ownedPtr == nullptr) {
            return false;
        }
        if (ownedPtr->id != id || !ownedPtr->isValid()) {
            return false;
        }

        const auto hashIt = hashIndex_.find(id);
        if (hashIt == hashIndex_.end()) {
            return false;
        }
        if (hashIt->second != ownedPtr.get()) {
            return false;
        }
    }

    for (const auto& [id, rawPtr] : hashIndex_) {
        if (rawPtr == nullptr) {
            return false;
        }
        const auto orderedIt = orderedOwner_.find(id);
        if (orderedIt == orderedOwner_.end()) {
            return false;
        }
        if (orderedIt->second.get() != rawPtr) {
            return false;
        }
    }

    return true;
}

} // namespace sensor
