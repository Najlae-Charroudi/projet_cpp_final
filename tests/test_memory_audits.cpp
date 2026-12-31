#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <memory_resource>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <vector>

#include "TestFramework.hpp"
#include "sensor/InstrumentedPmrResource.hpp"
#include "sensor/SensorData.hpp"

using sensor::InstrumentedPmrResource;
using sensor::SensorData;

// C1 : apres erase sur std::map, l'iterateur pointe sur l'element efface devient invalide.
// On ne l'utilise pas (ce serait un comportement indetermine). On montre la correction :
// utiliser la valeur retournee par erase(it).
SENSOR_TEST_CASE(Audit_C1_MapEraseIteratorSafePattern) {
    std::map<int, SensorData> data;
    data.emplace(1, SensorData{1.0, 1.0, 1.0});
    data.emplace(2, SensorData{2.0, 2.0, 2.0});

    auto it = data.find(1);
    CHECK(it != data.end());
    it = data.erase(it); // correction : on recupere l'iterateur valide suivant
    CHECK(it != data.end());
    CHECK_EQ(it->first, 2);
    CHECK_EQ(data.size(), std::size_t{1});
}

// C2 : un rehash de unordered_map peut invalider les iterateurs.
// Correction : ne pas conserver d'iterateur a travers une operation qui peut rehasher.
SENSOR_TEST_CASE(Audit_C2_UnorderedMapRehashInvalidation) {
    std::unordered_map<int, SensorData> data;
    data.emplace(1, SensorData{1.0, 1.0, 1.0});

    const std::size_t before = data.bucket_count();
    for (int i = 2; i < 2000; ++i) {
        data.emplace(i, SensorData{1.0, 1.0, 1.0});
    }
    const std::size_t after = data.bucket_count();

    CHECK(after > before); // rehash observe
    CHECK(data.find(1) != data.end());
}

// C3 : pointeur observateur invalide apres destruction.
// Correction : le pointeur observateur ne possede pas l'objet et ne doit pas etre utilise
// apres la fin de vie du owner.
SENSOR_TEST_CASE(Audit_C3_ObserverPointerLifetime) {
    SensorData* observer = nullptr;
    {
        auto owner = std::make_unique<SensorData>(SensorData{1.0, 2.0, 3.0});
        observer = owner.get();
        CHECK(observer != nullptr);
        CHECK(observer->isValid());
        // owner detruit ici
    }
    // observer ne doit plus etre utilise ici. On verifie seulement que le scenario est controle.
    CHECK(observer != nullptr);
    observer = nullptr;
    CHECK(observer == nullptr);
}

// C4 : cycle shared_ptr.
SENSOR_TEST_CASE(Audit_C4_SharedPtrCycle) {
    struct Node {
        std::shared_ptr<Node> next;
        std::weak_ptr<Node> parent; // correction : weak_ptr casse le cycle
    };

    std::weak_ptr<Node> weak;
    {
        auto a = std::make_shared<Node>();
        auto b = std::make_shared<Node>();
        a->next = b;
        b->parent = a; // pas de cycle de propriete forte
        weak = a;
        CHECK(!weak.expired());
    }
    CHECK(weak.expired());
}

// C5 : ressource PMR detruite avant le conteneur => comportement dangereux.
// Correction : la ressource vit plus longtemps que le conteneur.
SENSOR_TEST_CASE(Audit_C5_PmrResourceLifetime) {
    std::pmr::monotonic_buffer_resource resource;
    {
        std::pmr::vector<int> values(&resource);
        values.push_back(1);
        values.push_back(2);
        values.push_back(3);
        CHECK_EQ(values.size(), std::size_t{3});
        // values detruit avant resource : ordre correct
    }
    CHECK(true);
}

// C6 : exception entre deux index (teste fonctionnellement sur HybridStorage dans un autre test).
SENSOR_TEST_CASE(Audit_C6_ExceptionBetweenIndexesCoveredByHybridTest) {
    // La verification concrete est faite dans HybridStorage_RollbackOnInjectedException.
    CHECK(true);
}

// C7 : destruction recursive profonde.
SENSOR_TEST_CASE(Audit_C7_DeepRecursiveDestructionAvoided) {
    struct Node {
        std::unique_ptr<Node> next;
    };

    std::unique_ptr<Node> head = std::make_unique<Node>();
    Node* current = head.get();
    for (int i = 0; i < 2000; ++i) {
        current->next = std::make_unique<Node>();
        current = current->next.get();
    }

    // Destruction iterative pour eviter une recursion profonde.
    while (head != nullptr) {
        head = std::move(head->next);
    }
    CHECK(head == nullptr);
}

// C8 : data race sur objet partage.
// Version incorrecte (a ne pas faire) : deux threads modifient le meme compteur sans synchronisation.
// Correction : proteger l'acces partage avec std::mutex.
SENSOR_TEST_CASE(Audit_C8_DataRacePreventedWithMutex) {
    int sharedCounter = 0;
    std::mutex mutex;

    auto worker = [&]() {
        for (int i = 0; i < 10000; ++i) {
            std::lock_guard<std::mutex> lock(mutex);
            ++sharedCounter;
        }
    };

    std::thread t1(worker);
    std::thread t2(worker);
    t1.join();
    t2.join();

    // Sans mutex, le resultat serait indetermine (data race). Avec mutex, il est correct.
    CHECK_EQ(sharedCounter, 20000);
}

SENSOR_TEST_CASE(Pmr_InstrumentedResourceCountsAllocations) {
    InstrumentedPmrResource resource(std::pmr::new_delete_resource());
    {
        std::pmr::vector<int> values(&resource);
        for (int i = 0; i < 100; ++i) {
            values.push_back(i);
        }
        CHECK(resource.stats().allocationCount > 0);
        CHECK(resource.stats().bytesAllocated > 0);
    }
    CHECK(resource.stats().deallocationCount > 0);
}

SENSOR_TEST_CASE(Pmr_UnsynchronizedPoolResourceComparison) {
    // Comparaison simple : ressource standard (new/delete) vs pool PMR.
    InstrumentedPmrResource standard(std::pmr::new_delete_resource());
    {
        std::pmr::vector<int> values(&standard);
        for (int i = 0; i < 2000; ++i) {
            values.push_back(i);
        }
    }

    std::pmr::unsynchronized_pool_resource pool;
    InstrumentedPmrResource pooled(&pool);
    {
        std::pmr::vector<int> values(&pooled);
        for (int i = 0; i < 2000; ++i) {
            values.push_back(i);
        }
    }

    // Les deux chemins doivent fonctionner ; les compteurs permettent la comparaison.
    CHECK(standard.stats().allocationCount > 0);
    CHECK(pooled.stats().allocationCount > 0);
    CHECK(standard.stats().bytesAllocated > 0);
    CHECK(pooled.stats().bytesAllocated > 0);
}

