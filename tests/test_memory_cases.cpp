// tests/test_memory_cases.cpp
//
// Quatre cas memoire isoles et documentes (C1, C2, C3, C6).
//
// Chaque cas propose :
//   - une fonction demoBadCx() contenant le pattern FAUTEUX (comportement
//     indefini). Elle n'est appelee que sur demande, via l'option CLI
//     `--demo-bad=Cx` de sensor_tests, et jamais par la suite CTest par defaut.
//   - un SENSOR_TEST_CASE Memory_Cx_... verifiant la version CORRIGEE.
//     Ces tests sont executes par la suite de validation et doivent passer
//     (code retour 0) sous Debug, Release et ASan+UBSan.
//
// src/main.cpp et le contrat public IStorage ne sont pas modifies.

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <memory_resource>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "TestFramework.hpp"
#include "sensor/HybridStorage.hpp"
#include "sensor/InstrumentedPmrResource.hpp"

using sensor::HybridStorage;
using sensor::SensorData;
using sensor::SensorRecord;

namespace {

SensorRecord makeRecord(int id,
                        double speed = 42.5,
                        double flow = 120.0,
                        double occupancy = 55.0) {
    return SensorRecord{id, "Capteur", "Zone-A", "Radar",
                        SensorData{speed, flow, occupancy}, true};
}

} // namespace

// =====================================================================
// C1 - Iterateur utilise apres erase sur std::map
// =====================================================================
//
// Cause       : appeler data.erase(it) invalide l'iterateur it. Le
//               dereferencer ensuite est un comportement indefini.
// Correction  : utiliser la valeur de retour de erase, qui pointe sur
//               l'element suivant (it = data.erase(it)).
// Preuve      : le test parcours et supprime en securite sans invalidation.

// --- Version FAUTEUSE (isolee, appelee uniquement via --demo-bad=C1) ---
void demoBadC1() {
    std::map<int, SensorData> data;
    data.emplace(1, SensorData{1.0, 1.0, 1.0});
    data.emplace(2, SensorData{2.0, 2.0, 2.0});

    auto it = data.find(1);
    data.erase(it);          // it devient invalide
    // Comportement indefini : dereference d'un iterateur invalide.
    (void)it->first;         // <-- UB : lecture sur un iterateur efface
}

// --- Version corrigee, verifiee par un test ---
SENSOR_TEST_CASE(Memory_C1_MapEraseIteratorSafePattern) {
    std::map<int, SensorData> data;
    data.emplace(1, SensorData{1.0, 1.0, 1.0});
    data.emplace(2, SensorData{2.0, 2.0, 2.0});

    auto it = data.find(1);
    CHECK(it != data.end());
    it = data.erase(it); // correction : on recupere l'iterateur valide suivant
    CHECK(it != data.end());
    CHECK_EQ(it->first, 2);
    CHECK_EQ(data.size(), std::size_t{1});

    // Parcours securise apres suppression : aucune invalidation.
    std::vector<int> keys;
    for (const auto& [key, value] : data) {
        (void)value;
        keys.push_back(key);
    }
    CHECK(keys == std::vector<int>{2});

    // Suppression du dernier element avec la meme pattern securisee.
    it = data.find(2);
    CHECK(it != data.end());
    it = data.erase(it);
    CHECK(it == data.end());
    CHECK_EQ(data.size(), std::size_t{0});
}

// =====================================================================
// C2 - Iterateur de std::unordered_map invalide par rehash
// =====================================================================
//
// Cause       : conserver un iterateur d'unordered_map a travers des
//               insertions qui declenchent un rehash() invalide cet
//               iterateur. S'en servir ensuite est un comportement indefini.
// Correction  : ne pas conserver d'iterateur across une operation pouvant
//               rehasher ; preferer l'acces par cle (find) et/ou reserver
//               la capacite (reserve) pour eviter le rehash. Les objets
//               possedes via unique_ptr restent valides car le conteneur
//               stocke des pointeurs stables.
// Preuve      : le test force un rehash (bucket_count change) puis verifie
//               l'acces par cle et la validite d'objets possedes.

// --- Version FAUTEUSE (isolee, --demo-bad=C2) ---
void demoBadC2() {
    std::unordered_map<int, SensorData> data;
    data.emplace(1, SensorData{1.0, 1.0, 1.0});

    auto it = data.find(1); // iterateur retenu avant le rehash
    for (int i = 2; i < 20000; ++i) {
        data.emplace(i, SensorData{1.0, 1.0, 1.0}); // peut declencher rehash()
    }
    // it est probablement invalide apres le rehash.
    // Comportement indefini si on dereference it ici.
    (void)it;
}

// --- Version corrigee, verifiee par un test ---
SENSOR_TEST_CASE(Memory_C2_UnorderedMapRehashInvalidation) {
    std::unordered_map<int, std::unique_ptr<SensorData>> data;

    const std::size_t before = data.bucket_count();
    for (int i = 1; i < 2000; ++i) {
        data.emplace(i, std::make_unique<SensorData>(SensorData{1.0, 1.0, 1.0}));
    }
    const std::size_t after = data.bucket_count();

    // On force l'observation d'un rehash (nombre de paniers change).
    CHECK(after > before);

    // Acces par cle : toujours valide apres rehash, l'iterateur n'est pas conserve.
    CHECK(data.find(1) != data.end());
    CHECK(data.find(1)->second != nullptr);
    CHECK(data.find(1)->second->isValid());

    // Les objets possedes restent valides : leurs adresses ne bougent pas.
    const SensorData* ptr1 = data.find(1)->second.get();
    CHECK(ptr1 != nullptr);

    // Aucun iterateur n'est retenu a travers le rehash : pas d'invalidation.
    CHECK_EQ(data.size(), std::size_t{1999});
}

// =====================================================================
// C3 - Pointeur observateur utilise apres destruction de son objet
// =====================================================================
//
// Cause       : un pointeur brut SensorRecord* (index observateur secondaire,
//               comme dans HybridStorage) pointe vers un objet detruit ; l'utiliser
//               ensuite est un use-after-free.
// Correction  : invalider explicitement l'index observateur avant la destruction
//               des objets (clear() vide hashIndex_ avant orderedOwner_).
//               On verifie qu'aucun pointeur pendants ne subsiste apres
//               erase() et clear().
// Preuve      : le test confirme que get() retourne nullopt, contains() retourne
//               false et validate() reste vrai apres erase()/clear().

// --- Version FAUTEUSE (isolee, --demo-bad=C3) ---
void demoBadC3() {
    SensorRecord* observer = nullptr;
    {
        auto owner = std::make_unique<SensorRecord>(makeRecord(1));
        observer = owner.get(); // pointeur observateur non possesseur
    } // owner detruit : observer devient un pointeur dangling
    // Use-after-free : lecture d'un objet detruit.
    volatile bool valid = observer->isValid(); // <-- UAF
    (void)valid;
}

// --- Version corrigee, verifiee par un test ---
SENSOR_TEST_CASE(Memory_C3_ObserverPointerLifetime) {
    HybridStorage storage;
    CHECK(storage.put(1, makeRecord(1)));
    CHECK(storage.put(2, makeRecord(2)));

    CHECK(storage.contains(1));
    CHECK(storage.contains(2));

    // Suppression d'un element : l'index hybride reste coherent, aucun
    // pointeur pendants ne subsiste (hashIndex_ est nettoye dans erase()).
    CHECK(storage.erase(1));
    CHECK(!storage.contains(1));
    CHECK(storage.contains(2));
    CHECK_EQ(storage.size(), std::size_t{1});
    CHECK(storage.validate());

    // Clear : vide l'index observateur avant de detruire les objets.
    storage.clear();
    CHECK_EQ(storage.size(), std::size_t{0});
    CHECK(storage.keys().empty());
    CHECK(!storage.contains(2));
    CHECK(!storage.get(2).has_value());
    CHECK(storage.validate());
}

// =====================================================================
// C6 - Exception entre insertion dans deux index (HybridStorage)
// =====================================================================
//
// Cause       : une exception levee entre l'insertion dans orderedOwner_
//               (proprietaire) et l'insertion dans hashIndex_ (observateur)
//               laisse les deux indexes incoherents sans rollback.
// Correction  : utiliser le point d'extension onBeforeHashInsert pour
//               injecter l'exception, puis rollback dans le catch :
//               orderedOwner_.erase(insertedIt) retire l'entree.
// Preuve      : size() est inchange, la cle n'est pas presente, validate()
//               retourne true apres l'exception.

// Stockage hybride qui injecte une exception sur un id donne.
class FailingHybridStorage : public HybridStorage {
public:
    explicit FailingHybridStorage(int failOnId) : failOnId_(failOnId) {}

protected:
    void onBeforeHashInsert(int id) override {
        if (id == failOnId_) {
            throw std::runtime_error("injection C6 avant insertion hachee");
        }
    }

private:
    int failOnId_;
};

// --- Version FAUTEUSE (isolee, --demo-bad=C6) ---
// NaiveHybrid n'effectue aucun rollback : une exception entre les deux index
// laisse orderedOwner_ rempli et hashIndex_ vide (etat incoherent).
void demoBadC6() {
    struct NaiveHybrid {
        bool put(int id, const SensorRecord& record) {
            if (!record.isValid()) return false;
            auto owned = std::make_unique<SensorRecord>(record);
            auto* raw = owned.get();
            orderedOwner_.emplace(id, std::move(owned)); // possesseur
            throw std::runtime_error("echec simule avant l'index hache");
            hashIndex_.emplace(id, raw); // jamais atteint
            return true;
        }
        std::size_t orderedSize() const noexcept { return orderedOwner_.size(); }
        std::size_t hashSize() const noexcept { return hashIndex_.size(); }
        bool isConsistent() const noexcept {
            return orderedOwner_.size() == hashIndex_.size();
        }
        std::map<int, std::unique_ptr<SensorRecord>> orderedOwner_;
        std::unordered_map<int, SensorRecord*> hashIndex_;
    };

    NaiveHybrid storage;
    bool threw = false;
    try {
        storage.put(1, makeRecord(1));
    } catch (const std::exception& error) {
        (void)error;
        threw = true;
    }
    (void)threw;
    // Etat incoherent : orderedOwner_ != hashIndex_ (pas de rollback).
    (void)storage.isConsistent();
}

// --- Version corrigee, verifiee par un test ---
SENSOR_TEST_CASE(Memory_C6_ExceptionBetweenIndexesRollback) {
    FailingHybridStorage storage(42);

    CHECK(storage.put(1, makeRecord(1)));
    CHECK_EQ(storage.size(), std::size_t{1});
    CHECK(storage.validate());

    // Injection d'une exception entre les deux indexes.
    bool threw = false;
    try {
        storage.put(42, makeRecord(42));
    } catch (const std::runtime_error&) {
        threw = true;
    }
    CHECK(threw);

    // Rollback : l'entree est retiree de orderedOwner_, taille inchangee.
    CHECK_EQ(storage.size(), std::size_t{1});
    CHECK(storage.contains(1));
    CHECK(!storage.contains(42));
    CHECK(storage.keys() == std::vector<int>{1});

    // Coherence restauree : validate() retourne vrai apres l'exception.
    CHECK(storage.validate());
}

// PMR : la ressource doit survivre au conteneur qu'elle alimente.
// Verifie qu'aucun use-after-free ne survient quand le conteneur est detruit
// avant la ressource PMR (ordre correct), et que les compteurs sont coherents.
SENSOR_TEST_CASE(Pmr_ResourceOutlivesContainer) {
    using sensor::InstrumentedPmrResource;

    InstrumentedPmrResource resource(std::pmr::new_delete_resource());
    std::uint64_t allocsBefore = resource.stats().allocationCount;

    {
        std::pmr::vector<int> values(&resource);
        for (int i = 0; i < 1000; ++i) {
            values.push_back(i);
        }
        CHECK_EQ(values.size(), std::size_t{1000});
        // values detruit ici, avant resource : ordre correct, pas de use-after-free.
    }

    // resource encor vivant : on peut allouer a nouveau.
    {
        std::pmr::vector<int> more(&resource);
        more.push_back(42);
        CHECK_EQ(more.size(), std::size_t{1});
    }

    CHECK(resource.stats().allocationCount > allocsBefore);
    CHECK(resource.stats().deallocationCount > 0);
    // currentBytes doit etre retombe a 0 apres liberation de tous les vecteurs.
    CHECK(resource.stats().currentBytes == std::uint64_t{0});
}
