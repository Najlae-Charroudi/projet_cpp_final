// Demonstrations volontairement incorrectes des cas C1 a C8.
// Ce binaire est isole : il n'est pas ajoute a CTest et n'est pas utilise par sensor_app.
// Chaque cas s'execute individuellement : ./sensor_audit_demos C1 ... C8.

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <map>
#include <memory>
#include <memory_resource>
#include <stdexcept>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <vector>

#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "sensor/SensorData.hpp"

namespace {

// C1 : utiliser un iterateur de std::map apres erase.
// Detection attendue : _GLIBCXX_DEBUG (ASan ne detecte pas cette invalidation).
void demoC1() {
    std::cout << "[C1] iterateur utilise apres erase sur std::map\n";
    std::map<int, int> data{{1, 10}, {2, 20}};
    auto it = data.find(1);
    data.erase(it);
    std::cout << "[C1] lecture volontairement incorrecte: " << it->second << '\n';
}

// C2 : conserver un iterateur de std::unordered_map a travers un rehash.
// Detection attendue : _GLIBCXX_DEBUG.
void demoC2() {
    std::cout << "[C2] iterateur de unordered_map utilise apres rehash\n";
    std::unordered_map<int, int> data;
    data.emplace(1, 10);
    auto it = data.begin();
    for (int i = 2; i < 20000; ++i) {
        data.emplace(i, i * 10);
    }
    std::cout << "[C2] bucket_count apres insertions: " << data.bucket_count() << '\n';
    std::cout << "[C2] lecture volontairement incorrecte: " << it->second << '\n';
}

// C3 : pointeur vers un objet detruit (use-after-free).
// Detection attendue : AddressSanitizer.
void demoC3() {
    std::cout << "[C3] pointeur observe apres destruction de son objet\n";
    auto* pointer = new sensor::SensorData{42.5, 120.0, 55.0};
    delete pointer;
    volatile double value = pointer->speed;
    std::cout << "[C3] lecture volontairement incorrecte: " << value << '\n';
}

// C4 : cycle de propriete avec shared_ptr (fuite memoire).
// Detection attendue : LeakSanitizer (ASAN_OPTIONS=detect_leaks=1).
struct CyclicNode {
    std::shared_ptr<CyclicNode> next;
    std::uint64_t payload[8]{};
};

void demoC4() {
    std::cout << "[C4] cycle de propriete shared_ptr -> shared_ptr\n";
    {
        auto first = std::make_shared<CyclicNode>();
        auto second = std::make_shared<CyclicNode>();
        first->next = second;
        second->next = first;
    }
    std::cout << "[C4] portee terminee; LeakSanitizer doit signaler le cycle\n";
}

// C5 : ressource PMR detruite avant le conteneur qui l'utilise.
// Detection attendue : AddressSanitizer (use-after-free sur la ressource).
void demoC5() {
    std::cout << "[C5] ressource PMR detruite avant son conteneur\n";
    auto* resource = new std::pmr::monotonic_buffer_resource();
    auto* values = new std::pmr::vector<int>(resource);
    for (int i = 0; i < 100; ++i) {
        values->push_back(i);
    }

    delete resource;
    for (int i = 0; i < 10000; ++i) {
        values->push_back(i);
    }

    delete values;
    std::cout << "[C5] fin (la ressource etait deja detruite)\n";
}

// C6 : insertion dans deux index sans rollback.
// Demonstration sure : aucune ressource invalide, seulement un etat incoherent.
class NaiveHybrid {
public:
    bool put(int id, const sensor::SensorData& data) {
        auto owned = std::make_unique<sensor::SensorData>(data);
        auto* raw = owned.get();
        orderedOwner_.emplace(id, std::move(owned));
        failBeforeHashInsert();
        hashIndex_.emplace(id, raw);
        return true;
    }

    [[nodiscard]] std::size_t orderedSize() const noexcept {
        return orderedOwner_.size();
    }

    [[nodiscard]] std::size_t hashSize() const noexcept {
        return hashIndex_.size();
    }

    [[nodiscard]] bool isConsistent() const noexcept {
        return orderedOwner_.size() == hashIndex_.size();
    }

private:
    static void failBeforeHashInsert() {
        throw std::runtime_error("echec simule avant l'insertion dans l'index hache");
    }

    std::map<int, std::unique_ptr<sensor::SensorData>> orderedOwner_;
    std::unordered_map<int, sensor::SensorData*> hashIndex_;
};

void demoC6() {
    std::cout << "[C6] exception entre les deux index sans rollback\n";
    NaiveHybrid storage;
    try {
        storage.put(1, sensor::SensorData{10.0, 20.0, 30.0});
    } catch (const std::exception& error) {
        std::cout << "[C6] exception: " << error.what() << '\n';
    }

    std::cout << "[C6] taille index ordonne: " << storage.orderedSize() << '\n';
    std::cout << "[C6] taille index hache: " << storage.hashSize() << '\n';
    std::cout << "[C6] index coherents: " << (storage.isConsistent() ? "oui" : "non") << '\n';
}

// C7 : destruction recursive d'une structure profonde.
// La demonstration est executee dans un processus enfant pour isoler le crash.
void destroyDeepChain(int depth) {
    struct Node {
        std::unique_ptr<Node> next;
    };

    std::unique_ptr<Node> head = std::make_unique<Node>();
    Node* current = head.get();
    for (int i = 1; i < depth; ++i) {
        current->next = std::make_unique<Node>();
        current = current->next.get();
    }
    std::cout << "[C7] enfant: destruction recursive de " << depth << " noeuds\n";
    std::cout.flush();
    // head est detruit ici, recursivement via unique_ptr.
}

void demoC7() {
    std::cout << "[C7] destruction recursive profonde (processus enfant isole)\n";

    int depth = 1000000;
    if (const char* raw = std::getenv("SENSOR_C7_DEPTH")) {
        const int parsed = std::atoi(raw);
        if (parsed > 0) {
            depth = parsed;
        }
    }

    const pid_t child = fork();
    if (child < 0) {
        std::cerr << "[C7] fork impossible\n";
        return;
    }

    if (child == 0) {
        try {
            destroyDeepChain(depth);
            _exit(0);
        } catch (...) {
            _exit(2);
        }
    }

    int status = 0;
    if (waitpid(child, &status, 0) < 0) {
        std::cerr << "[C7] waitpid impossible\n";
        return;
    }

    if (WIFSIGNALED(status)) {
        std::cout << "[C7] enfant termine par signal " << WTERMSIG(status)
                  << " (crash attendu si la pile est depassee)\n";
    } else if (WIFEXITED(status)) {
        const int code = WEXITSTATUS(status);
        if (code == 0) {
            std::cout << "[C7] enfant termine normalement (pas de crash a cette profondeur)\n";
        } else if (code == 1) {
            std::cout << "[C7] terminaison anormale (code 1: crash ou stack-overflow "
                         "rapporte par le sanitizer)\n";
        } else {
            std::cout << "[C7] echec enfant avec le code " << code << '\n';
        }
    }
}

// C8 : data race sur un entier partage.
// Detection attendue : ThreadSanitizer (build separe).
void demoC8() {
    std::cout << "[C8] data race sur un compteur partage\n";
    int sharedCounter = 0;
    auto worker = [&sharedCounter]() {
        for (int i = 0; i < 200000; ++i) {
            ++sharedCounter;
        }
    };

    std::thread first(worker);
    std::thread second(worker);
    first.join();
    second.join();

    std::cout << "[C8] valeur finale non deterministe: " << sharedCounter << '\n';
}

void printUsage() {
    std::cerr << "Usage: sensor_audit_demos C1|C2|C3|C4|C5|C6|C7|C8\n";
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        printUsage();
        return 2;
    }

    const std::string_view demo = argv[1];
    if (demo == "C1") {
        demoC1();
    } else if (demo == "C2") {
        demoC2();
    } else if (demo == "C3") {
        demoC3();
    } else if (demo == "C4") {
        demoC4();
    } else if (demo == "C5") {
        demoC5();
    } else if (demo == "C6") {
        demoC6();
    } else if (demo == "C7") {
        demoC7();
    } else if (demo == "C8") {
        demoC8();
    } else {
        printUsage();
        return 2;
    }

    return 0;
}
