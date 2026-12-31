#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <memory_resource>
#include <numeric>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

#include "sensor/InstrumentedPmrResource.hpp"
#include "sensor/InstrumentedStorage.hpp"
#include "sensor/StorageFactory.hpp"

using namespace sensor;

namespace {

struct Stats {
    double medianNs{0.0};
    double minNs{0.0};
    double maxNs{0.0};
    double meanNs{0.0};
    double stddevNs{0.0};
};

Stats computeStats(std::vector<double> values) {
    std::sort(values.begin(), values.end());
    Stats s;
    s.minNs = values.front();
    s.maxNs = values.back();
    const std::size_t n = values.size();
    if (n % 2 == 0) {
        s.medianNs = (values[n / 2 - 1] + values[n / 2]) / 2.0;
    } else {
        s.medianNs = values[n / 2];
    }
    double sum = 0.0;
    for (double v : values) sum += v;
    s.meanNs = sum / static_cast<double>(n);
    double var = 0.0;
    for (double v : values) {
        const double d = v - s.meanNs;
        var += d * d;
    }
    s.stddevNs = std::sqrt(var / static_cast<double>(n));
    return s;
}

long readRssKb() {
    std::ifstream in("/proc/self/status");
    std::string key;
    long value = 0;
    std::string unit;
    while (in >> key) {
        if (key == "VmRSS:") {
            in >> value >> unit;
            return value;
        }
        std::string rest;
        std::getline(in, rest);
    }
    return 0;
}

std::vector<int> makeKeys(std::size_t n, const std::string& order, std::mt19937& rng) {
    std::vector<int> keys;
    keys.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        keys.push_back(static_cast<int>(i + 1));
    }
    if (order == "random") {
        std::shuffle(keys.begin(), keys.end(), rng);
    } else if (order == "descending") {
        std::reverse(keys.begin(), keys.end());
    }
    return keys;
}

SensorRecord makeRecord(int key) {
    return SensorRecord{key, "Capteur-" + std::to_string(key), "Zone-A", "Radar",
                        SensorData{static_cast<double>(key % 400), static_cast<double>(key % 10000),
                                   static_cast<double>(key % 101)},
                        true};
}

std::unique_ptr<IStorage> makeStorage(const std::string& name, bool instrumented) {
    StorageKind kind = StorageKind::Tree;
    if (name == "HashStorage") kind = StorageKind::Hash;
    if (name == "HybridStorage") kind = StorageKind::Hybrid;

    std::unique_ptr<IStorage> storage = StorageFactory::create(kind);
    if (instrumented) {
        storage = std::make_unique<InstrumentedStorage>(std::move(storage));
    }
    return storage;
}

double measureInsert(const std::string& storageName, const std::vector<int>& keys, bool instrumented) {
    auto storage = makeStorage(storageName, instrumented);
    const auto start = std::chrono::steady_clock::now();
    for (int key : keys) {
        storage->put(key, makeRecord(key));
    }
    const auto end = std::chrono::steady_clock::now();
    return static_cast<double>(std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count());
}

double measureLookup(const std::string& storageName, const std::vector<int>& keys,
                     const std::vector<int>& lookupKeys, bool instrumented) {
    auto storage = makeStorage(storageName, instrumented);
    for (int key : keys) {
        storage->put(key, makeRecord(key));
    }
    std::size_t sink = 0;
    const auto start = std::chrono::steady_clock::now();
    for (int key : lookupKeys) {
        auto found = storage->get(key);
        if (found.has_value()) {
            sink = sink + 1;
        }
    }
    const auto end = std::chrono::steady_clock::now();
    if (sink == static_cast<std::size_t>(-1)) std::cerr << "";
    return static_cast<double>(std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count());
}

double measureErase(const std::string& storageName, const std::vector<int>& keys,
                    const std::vector<int>& eraseKeys, bool instrumented) {
    auto storage = makeStorage(storageName, instrumented);
    for (int key : keys) {
        storage->put(key, makeRecord(key));
    }
    const auto start = std::chrono::steady_clock::now();
    for (int key : eraseKeys) {
        storage->erase(key);
    }
    const auto end = std::chrono::steady_clock::now();
    return static_cast<double>(std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count());
}

double measureRange(const std::string& storageName, const std::vector<int>& keys,
                    int low, int high, int repeats, bool instrumented) {
    auto storage = makeStorage(storageName, instrumented);
    for (int key : keys) {
        storage->put(key, makeRecord(key));
    }
    std::size_t sink = 0;
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < repeats; ++i) {
        auto r = storage->range(low, high);
        sink = sink + r.size();
    }
    const auto end = std::chrono::steady_clock::now();
    if (sink == static_cast<std::size_t>(-1)) std::cerr << "";
    return static_cast<double>(std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count());
}

void writeRow(std::ofstream& out,
              const std::string& operation,
              const std::string& storage,
              std::size_t size,
              const std::string& variant,
              bool instrumented,
              const Stats& stats,
              int repetitions,
              std::uint64_t allocCount,
              std::uint64_t deallocCount,
              std::uint64_t bytesAllocated,
              std::uint64_t currentBytes,
              long rssKb) {
    out << operation << ',' << storage << ',' << size << ',' << variant << ','
        << (instrumented ? "with_decorator" : "without_decorator") << ','
        << repetitions << ',' << stats.medianNs << ',' << stats.minNs << ',' << stats.maxNs << ','
        << stats.meanNs << ',' << stats.stddevNs << ','
        << allocCount << ',' << deallocCount << ',' << bytesAllocated << ',' << currentBytes << ','
        << rssKb << '\n';
}

// =====================================================================
// Benchmark PMR : comparaison des allocateurs (standard, pool, monotonic)
// =====================================================================
// Benchmark PMR : comparaison des allocateurs (standard, pool, monotonic)
// =====================================================================

struct PmrSample {
    double ns{0.0};
    InstrumentedPmrResource::Stats stats;
    long rssKb{0};
};

struct PmrResult {
    std::string allocator;
    std::size_t size{0};
    double medianNs{0.0};
    double minNs{0.0};
    double maxNs{0.0};
    double stddevNs{0.0};
    std::uint64_t allocCount{0};
    std::uint64_t deallocCount{0};
    std::uint64_t bytesAllocated{0};
    std::uint64_t currentBytes{0};
    std::uint64_t upstreamAllocCount{0};
    std::uint64_t upstreamDeallocCount{0};
    std::uint64_t upstreamBytesAllocated{0};
    long rssKb{0};
};

// Mesure un allocateur PMR sur 'repetitions' iterations, retourne le resultat aggregé.
PmrResult measurePmrAllocator(const std::vector<int>& keys,
                              const std::string& allocator,
                              std::size_t bufferInitialBytes,
                              int repetitions) {
    PmrResult result;
    result.allocator = allocator;
    result.size = keys.size();

    std::vector<double> times;
    times.reserve(repetitions);

    // Derniers stats (de la derniere iteration) pour les compteurs memoire.
    InstrumentedPmrResource::Stats lastStats;
    long lastRss = 0;

    for (int r = 0; r < repetitions; ++r) {
        // Chaînage : amont instrumente -> pool/buffer -> ressource instrumente pour le conteneur.
        auto* upstreamInstr = new InstrumentedPmrResource(std::pmr::get_default_resource());

        std::pmr::memory_resource* pmrUpstream = upstreamInstr;
        std::pmr::unsynchronized_pool_resource* pool = nullptr;
        std::pmr::monotonic_buffer_resource* buf = nullptr;

        if (allocator == "unsynchronized_pool") {
            pool = new std::pmr::unsynchronized_pool_resource(pmrUpstream);
            pmrUpstream = pool;
        } else if (allocator == "monotonic_buffer") {
            buf = new std::pmr::monotonic_buffer_resource(bufferInitialBytes, pmrUpstream);
            pmrUpstream = buf;
        }

        auto* containerInstr = new InstrumentedPmrResource(pmrUpstream);

        const long rssBefore = readRssKb();
        auto start = std::chrono::steady_clock::now();

        {
            std::pmr::unordered_map<int, SensorData> m(containerInstr);
            for (int key : keys) {
                m.emplace(key, SensorData{
                    static_cast<double>(key % 400),
                    static_cast<double>(key % 10000),
                    static_cast<double>(key % 101)
                });
            }
            // Lectures pour verifier l'acces
            std::size_t sink = 0;
            for (int key : keys) {
                auto it = m.find(key);
                if (it != m.end()) sink += 1;
            }
            if (sink == static_cast<std::size_t>(-1)) std::cerr << "";
        } // destruction du conteneur (liberation des noeuds)

        auto end = std::chrono::steady_clock::now();

        times.push_back(static_cast<double>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count()));

        lastStats = containerInstr->stats();
        // Recupere les stats amont (allocation faites par le pool/buffer vers new_delete).
        containerInstr->takeUpstreamStatsFrom(*upstreamInstr);
        lastStats = containerInstr->stats();
        lastRss = readRssKb() - rssBefore;

        // Nettoyage dans l'ordre inverse de creation.
        delete containerInstr;
        if (buf) delete buf;
        if (pool) delete pool;
        delete upstreamInstr;
    }

    auto stats = computeStats(times);
    result.medianNs = stats.medianNs;
    result.minNs = stats.minNs;
    result.maxNs = stats.maxNs;
    result.stddevNs = stats.stddevNs;

    result.allocCount = lastStats.allocationCount;
    result.deallocCount = lastStats.deallocationCount;
    result.bytesAllocated = lastStats.bytesAllocated;
    result.currentBytes = lastStats.currentBytes;
    result.upstreamAllocCount = lastStats.upstreamAllocationCount;
    result.upstreamDeallocCount = lastStats.upstreamDeallocationCount;
    result.upstreamBytesAllocated = lastStats.upstreamBytesAllocated;
    result.rssKb = lastRss;

    return result;
}

void writePmrRow(std::ofstream& out, const PmrResult& r) {
    out << r.allocator << ',' << r.size << ','
        << r.medianNs << ',' << r.minNs << ',' << r.maxNs << ','
        << r.stddevNs << ','
        << r.allocCount << ',' << r.deallocCount << ','
        << r.bytesAllocated << ',' << r.currentBytes << ','
        << r.upstreamAllocCount << ',' << r.upstreamDeallocCount << ','
        << r.upstreamBytesAllocated << ','
        << r.rssKb << '\n';
}

} // namespace

int main(int argc, char** argv) {
    std::vector<std::size_t> sizes = {10000, 100000};
    int repetitions = 7;
    std::string outputPath = "results/benchmark_results.csv";

    if (argc > 1) outputPath = argv[1];
    if (argc > 2) {
        sizes.clear();
        std::string s = argv[2];
        std::size_t start = 0;
        while (start <= s.size()) {
            std::size_t comma = s.find(',', start);
            std::string part = s.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
            if (!part.empty()) sizes.push_back(static_cast<std::size_t>(std::stoull(part)));
            if (comma == std::string::npos) break;
            start = comma + 1;
        }
    }
    if (argc > 3) repetitions = std::stoi(argv[3]);

    std::ofstream out(outputPath);
    if (!out) {
        std::cerr << "Impossible d'ouvrir le fichier de sortie: " << outputPath << '\n';
        return 1;
    }
    out << "operation,storage,size,variant,decorator,repetitions,median_ns,min_ns,max_ns,mean_ns,stddev_ns,alloc_count,dealloc_count,bytes_allocated,current_bytes,rss_delta_kb\n";

    // Fichier dedie pour les resultats PMR (separé du benchmark classique).
    std::ofstream pmrOut("results/benchmark_pmr.csv");
    if (!pmrOut) {
        std::cerr << "Impossible d'ouvrir le fichier de sortie PMR: results/benchmark_pmr.csv\n";
        return 1;
    }
    pmrOut << "allocator,size,median_ns,min_ns,max_ns,stddev_ns,"
           << "alloc_count,dealloc_count,bytes_allocated,current_bytes,"
           << "upstream_alloc_count,upstream_dealloc_count,upstream_bytes_allocated,rss_kb\n";

    const std::vector<std::string> storages = {"TreeStorage", "HashStorage", "HybridStorage"};
    std::mt19937 rng(42);

    for (std::size_t n : sizes) {
        std::cout << "=== Taille " << n << " ===" << std::endl;

        for (const std::string& storage : storages) {
            for (const char* orderPtr : {"random", "ascending", "descending"}) {
                const std::string order = orderPtr;
                std::vector<double> samples;
                for (int r = 0; r < repetitions; ++r) {
                    std::vector<int> keys = makeKeys(n, order, rng);
                    samples.push_back(measureInsert(storage, keys, false));
                }
                writeRow(out, "insert", storage, n, order, false, computeStats(samples), repetitions, 0, 0, 0, 0, 0);
            }

            {
                std::vector<int> keys = makeKeys(n, "random", rng);
                std::vector<int> hitKeys = keys;
                std::shuffle(hitKeys.begin(), hitKeys.end(), rng);
                if (hitKeys.size() > 10000) hitKeys.resize(10000);

                std::vector<int> missKeys;
                missKeys.reserve(hitKeys.size());
                for (std::size_t i = 0; i < hitKeys.size(); ++i) missKeys.push_back(static_cast<int>(n + 100 + i));

                std::vector<double> hitSamples;
                std::vector<double> missSamples;
                for (int r = 0; r < repetitions; ++r) {
                    hitSamples.push_back(measureLookup(storage, keys, hitKeys, false));
                    missSamples.push_back(measureLookup(storage, keys, missKeys, false));
                }
                writeRow(out, "lookup_hit", storage, n, "random", false, computeStats(hitSamples), repetitions, 0, 0, 0, 0, 0);
                writeRow(out, "lookup_miss", storage, n, "random", false, computeStats(missSamples), repetitions, 0, 0, 0, 0, 0);
            }

            for (const char* orderPtr : {"random", "sequential"}) {
                const std::string order = orderPtr;
                std::vector<double> samples;
                for (int r = 0; r < repetitions; ++r) {
                    std::vector<int> keys = makeKeys(n, "random", rng);
                    std::vector<int> eraseKeys = keys;
                    if (order == "sequential") {
                        std::sort(eraseKeys.begin(), eraseKeys.end());
                    } else {
                        std::shuffle(eraseKeys.begin(), eraseKeys.end(), rng);
                    }
                    samples.push_back(measureErase(storage, keys, eraseKeys, false));
                }
                writeRow(out, "erase", storage, n, order, false, computeStats(samples), repetitions, 0, 0, 0, 0, 0);
            }

            {
                std::vector<int> keys = makeKeys(n, "random", rng);
                int minKey = 1;
                int maxKey = static_cast<int>(n);
                int narrowLow = maxKey / 2;
                int narrowHigh = narrowLow + std::max(1, maxKey / 100);
                int wideLow = minKey;
                int wideHigh = maxKey;
                const int rangeRepeats = 200;

                std::vector<double> narrowSamples;
                std::vector<double> wideSamples;
                for (int r = 0; r < repetitions; ++r) {
                    narrowSamples.push_back(measureRange(storage, keys, narrowLow, narrowHigh, rangeRepeats, false));
                    wideSamples.push_back(measureRange(storage, keys, wideLow, wideHigh, rangeRepeats, false));
                }
                writeRow(out, "range", storage, n, "narrow", false, computeStats(narrowSamples), repetitions, 0, 0, 0, 0, 0);
                writeRow(out, "range", storage, n, "wide", false, computeStats(wideSamples), repetitions, 0, 0, 0, 0, 0);
            }

            {
                std::vector<double> plain;
                std::vector<double> deco;
                for (int r = 0; r < repetitions; ++r) {
                    std::vector<int> keys = makeKeys(n, "random", rng);
                    plain.push_back(measureInsert(storage, keys, false));
                    deco.push_back(measureInsert(storage, keys, true));
                }
                writeRow(out, "insert_decorator", storage, n, "random_plain", false, computeStats(plain), repetitions, 0, 0, 0, 0, 0);
                writeRow(out, "insert_decorator", storage, n, "random_decorated", true, computeStats(deco), repetitions, 0, 0, 0, 0, 0);
            }
        }

        // =====================================================================
        // Benchmark PMR : comparatif allocateur standard / pool / monotonic.
        // 7 repetitions, mediane + dispersion, insert + lookup + destruction.
        // =====================================================================
        std::vector<int> keys = makeKeys(n, "random", rng);
        const std::size_t bufferInitialBytes = n * sizeof(SensorData) * 2;

        const std::vector<std::string> allocators = {
            "new_delete", "unsynchronized_pool", "monotonic_buffer"
        };

        for (const auto& alloc : allocators) {
            PmrResult r = measurePmrAllocator(keys, alloc, bufferInitialBytes, repetitions);
            writePmrRow(pmrOut, r);
            std::cout << "  [PMR] " << alloc << " n=" << n
                      << " median=" << r.medianNs / 1e6 << " ms"
                      << " alloc=" << r.allocCount
                      << " dealloc=" << r.deallocCount
                      << " bytes=" << r.bytesAllocated
                      << " active=" << r.currentBytes
                      << " upstream_alloc=" << r.upstreamAllocCount
                      << " rss=" << r.rssKb << " kB" << std::endl;
        }
    }

    pmrOut.close();

    std::cout << "Resultats ecrits dans " << outputPath << std::endl;
    std::cout << "RSS final (kB): " << readRssKb() << std::endl;
    return 0;
}
