# Plateforme de supervision de capteurs en mémoire — C++20

Projet C++20 de supervision de capteurs en RAM, centré sur la modélisation (`SensorRecord` / `SensorData`), le stockage interchangeable (Strategy), la création centralisée (Factory), une API simple (Facade) et une instrumentation optionnelle (Decorator).

## Fonctionnalités

- **Modèle** : `sensor::SensorRecord` (`id`, `name`, `location`, `type`, `measurement`, `active`). La mesure est un `sensor::SensorData` (`speed`, `flow`, `occupancy`) avec validation des plages : speed `[0,400]` km/h, flow `[0,10000]` m³/h, occupancy `[0,100]` %. `SensorRecord::isValid()` délègue à `SensorData::isValid()`.
- **Contrat commun** `IStorage` : `put`, `get`, `erase`, `contains`, `size`, `clear`, `range`, `keys`, `validate`. `put(id, record)` normalise `record.id` sur la clé et refuse une mesure invalide.
- **Stratégies** (Strategy) :
  - `TreeStorage` : `std::map<int, SensorRecord>` (ordre naturel).
  - `HashStorage` : `std::unordered_map<int, SensorRecord>` (recherche moyenne O(1), `keys()`/`range()` triés pour respecter le contrat).
  - `HybridStorage` : `std::map<int, std::unique_ptr<SensorRecord>>` propriétaire + index non propriétaire `std::unordered_map<int, SensorRecord*>` ; rollback si l'insertion dans l'index hash échoue ; `validate()` vérifie la cohérence des deux index.
- **Factory** : `StorageFactory::create(StorageKind)` est le seul point de création des stratégies concrètes et retourne `std::unique_ptr<IStorage>` via `std::make_unique`.
- **Facade** : `StorageEngine` possède un `std::unique_ptr<IStorage>` et expose `put`, `addRecord` (refuse un ID déjà utilisé), `updateRecord` (refuse un ID absent, conserve l'ID), `get`, `erase`, `keys`, `range`, `validate`, etc. La console passe par `addRecord`/`updateRecord`.
- **Decorator** : `InstrumentedStorage` enveloppe un `std::unique_ptr<IStorage>` et instrumente `put/get/erase/range/keys` (compteurs + durée totale).

`MapStorage` est conservé comme alias de `TreeStorage` (compatibilité).

## Application console

```bash
./build/sensor_app
```

Au démarrage, l'utilisateur choisit la stratégie (`Tree` / `Hash` / `Hybrid`) via `StorageEngine` (qui délègue à `StorageFactory`). Menu :
1. Ajouter un capteur
2. Supprimer un capteur
3. Modifier un capteur
4. Rechercher un capteur par ID
5. Afficher tous les capteurs (ordre croissant d'ID)
6. Quitter

Saisie par `std::getline` avec parsing explicite `int`/`double`/`bool`. Stockage **en mémoire RAM uniquement** : aucune persistance, base de données, réseau, web ni communication matérielle.

## Compilation

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j2
```

## Tests

```bash
ctest --test-dir build --output-on-failure
```

Suites : 69 tests d'origine conservés + 3 `SensorRecord` + 10 supervision = **82 tests**. Validés en Debug, Release, ASan/UBSan et TSan.

## Vérification mémoire (ASan/UBSan, TSan)

```bash
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -g"
cmake --build build-asan -j2
ASAN_OPTIONS=detect_leaks=1 ctest --test-dir build-asan --output-on-failure
```

ThreadSanitizer (concurrence) :

```bash
cmake -S . -B build-tsan -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-fsanitize=thread -fno-omit-frame-pointer -g"
cmake --build build-tsan -j2
ctest --test-dir build-tsan --output-on-failure
```

## Benchmarks (Release)

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release -j2
./build-release/sensor_benchmarks results/benchmark_10k_100k_sensorrecord.csv 10000,100000 7
```

Paramètres : `sensor_benchmarks [output_csv] [sizes_csv] [repetitions]`.
Les données sont préparées avant les mesures. Les résultats réels dépendent de la machine.

Résultats : fichiers historiques conservés dans `results/` ; nouveau run réel `results/benchmark_10k_100k_sensorrecord.csv` (Release, tailles 10000/100000, 7 répétitions, modèle `SensorRecord`) et synthèse `results/benchmark_sensorrecord_summary.md`. Les nombres ne sont pas inventés.

## Gestion mémoire

- RAII partout dans la logique métier ; `std::unique_ptr` / `std::make_unique` ; aucun `new`/`delete` manuel.
- Destructeur virtuel dans `IStorage`.
- `HybridStorage` : propriétaire unique par `unique_ptr` ; les pointeurs observateurs de l'index hash sont invalidés en sécurité (suppression de l'index hash avant destruction des propriétaires).

## Limites

- Stockage RAM uniquement, perdu à la fermeture (pas de persistance).
- `put()` renvoie `bool` ; les mesures invalides sont refusées.
- `keys()`/`range()` de `HashStorage` trient les clés pour garantir l'ordre croissant.
- Le moteur n'est pas thread-safe.

## Livrables

- Rapport : `docs/report/rapport_technique.pdf` (source `docs/report/rapport_technique.md`).
- Soutenance : `docs/soutenance/presentation.pptx` (source `docs/soutenance/presentation.md`).
- Résultats : `results/`.
- Archive : `/home/charroudinajlae71/projet_controle_cpp_final.zip`.
