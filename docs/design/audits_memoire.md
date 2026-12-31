# Audits mémoire C1-C8 — incident, démonstration et correction

Ce document décrit les huit cas d'audit mémoire du cahier des charges avancé (section 6).

Deux ensembles sont volontairement séparés :

- **Démonstrations incorrectes** : `tests/audit_demos.cpp`, compilées uniquement dans l'exécutable isolé `sensor_audit_demos`. Elles ne sont **jamais** ajoutées à CTest et ne sont **jamais** utilisées par `sensor_app`.
- **Tests corrigés** : les 69 tests de `sensor_tests`, exécutés par CTest, sans comportement indéfini volontaire.

## Compilation et exécution des démonstrations

Les démonstrations sont désactivées par défaut (`SENSOR_BUILD_AUDIT_DEMOS=OFF`).

```bash
# Build isolé avec ASan/UBSan. _GLIBCXX_DEBUG est ajouté automatiquement par CMake avec GCC.
cmake -S . -B /tmp/opencode/audit-demos-asan \
  -DCMAKE_BUILD_TYPE=Debug \
  -DSENSOR_BUILD_AUDIT_DEMOS=ON \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -g"
cmake --build /tmp/opencode/audit-demos-asan -j2 --target sensor_audit_demos

# Chaque incident est exécuté dans un processus séparé.
ASAN_OPTIONS=detect_leaks=1 /tmp/opencode/audit-demos-asan/sensor_audit_demos C1
ASAN_OPTIONS=detect_leaks=1 /tmp/opencode/audit-demos-asan/sensor_audit_demos C2
ASAN_OPTIONS=detect_leaks=1 /tmp/opencode/audit-demos-asan/sensor_audit_demos C3
ASAN_OPTIONS=detect_leaks=1 /tmp/opencode/audit-demos-asan/sensor_audit_demos C4
ASAN_OPTIONS=detect_leaks=1 /tmp/opencode/audit-demos-asan/sensor_audit_demos C5
ASAN_OPTIONS=detect_leaks=1 /tmp/opencode/audit-demos-asan/sensor_audit_demos C6
ASAN_OPTIONS=detect_leaks=0 /tmp/opencode/audit-demos-asan/sensor_audit_demos C7
```

C8 nécessite ThreadSanitizer dans un build séparé :

```bash
cmake -S . -B /tmp/opencode/audit-demos-tsan \
  -DCMAKE_BUILD_TYPE=Debug \
  -DSENSOR_BUILD_AUDIT_DEMOS=ON \
  -DCMAKE_CXX_FLAGS="-fsanitize=thread -fno-omit-frame-pointer -g"
cmake --build /tmp/opencode/audit-demos-tsan -j2 --target sensor_audit_demos
/tmp/opencode/audit-demos-tsan/sensor_audit_demos C8
```

## C1 — Itérateur utilisé après `erase` (`std::map`)

- **Incident** : `erase(it)` détruit le nœud ; l'itérateur devient invalide, puis est déréférencé.
- **Cause** : le nœud supprimé n'existe plus dans l'arbre.
- **Démonstration** : `sensor_audit_demos C1` (dans `tests/audit_demos.cpp`).
- **Outil** : `_GLIBCXX_DEBUG` (les itérateurs de `std::map` sont vérifiés par libstdc++).
- **Résultat observé** : arrêt du processus avec `attempt to dereference a singular iterator` (code 134/abort).
- **Correction** : utiliser `it = data.erase(it)` ou ne plus utiliser l'itérateur après l'effacement.
- **Test corrigé** : `Audit_C1_MapEraseIteratorSafePattern` (`tests/test_memory_audits.cpp`).

## C2 — Itérateur de `std::unordered_map` invalidé par un rehash

- **Incident** : un itérateur est conservé pendant des insertions ; un rehash réorganise les buckets et l'invalide.
- **Cause** : le rehash réalloue la table de buckets.
- **Démonstration** : `sensor_audit_demos C2`.
- **Outil** : `_GLIBCXX_DEBUG` (ASan seul ne détecte pas cette invalidation).
- **Résultat observé** : arrêt avec `attempt to dereference a singular iterator` après le rehash (code 134/abort).
- **Correction** : ne pas conserver l'itérateur à travers une opération susceptible de rehasher ; relocaliser avec `find()`.
- **Test corrigé** : `Audit_C2_UnorderedMapRehashInvalidation`.

## C3 — Pointeur observateur utilisé après destruction de son objet

- **Incident** : un pointeur brut pointe vers un objet détruit, puis est déréférencé.
- **Cause** : le pointeur observateur ne possède pas l'objet et survit à sa fin de vie.
- **Démonstration** : `sensor_audit_demos C3`.
- **Outil** : AddressSanitizer.
- **Résultat observé** : `heap-use-after-free` sur la lecture de `SensorData::speed` (processus avorté).
- **Correction** : propriété claire par `unique_ptr`/RAII, portée limitée et remise à `nullptr` après usage.
- **Test corrigé** : `Audit_C3_ObserverPointerLifetime`.

## C4 — Cycle de propriété avec `shared_ptr`

- **Incident** : deux objets se possèdent mutuellement avec des `shared_ptr` ; leurs compteurs ne retombent jamais à zéro.
- **Cause** : cycle de références fortes.
- **Démonstration** : `sensor_audit_demos C4`.
- **Outil** : LeakSanitizer (`ASAN_OPTIONS=detect_leaks=1`).
- **Résultat observé** : `SUMMARY: AddressSanitizer: 192 byte(s) leaked in 2 allocation(s)` à la sortie du processus.
- **Correction** : utiliser `std::weak_ptr` pour la référence non propriétaire (lien retour).
- **Test corrigé** : `Audit_C4_SharedPtrCycle` (vérifie que `weak_ptr` expire après la portée).

## C5 — Ressource `std::pmr` détruite avant le conteneur

- **Incident** : un conteneur PMR continue d'utiliser une ressource déjà détruite.
- **Cause** : mauvais ordre de durée de vie entre la ressource et le conteneur.
- **Démonstration** : `sensor_audit_demos C5`.
- **Outil** : AddressSanitizer.
- **Résultat observé** : `heap-use-after-free` lors de l'allocation dans le conteneur après destruction de la ressource.
- **Correction** : déclarer la ressource avant le conteneur, ou garantir qu'elle vit au moins aussi longtemps que lui.
- **Test corrigé** : `Audit_C5_PmrResourceLifetime` (ordre de destruction correct).

## C6 — Exception entre l'insertion dans deux index

- **Incident** : l'index ordonné est mis à jour, puis une exception survient avant la mise à jour de l'index haché ; les deux index divergent.
- **Cause** : opération non atomique sur deux structures.
- **Démonstration** : `sensor_audit_demos C6` (classe `NaiveHybrid` locale, sans rollback).
- **Outil** : exécution normale (aucune ressource invalide n'est utilisée).
- **Résultat observé** : `taille index ordonne: 1`, `taille index hache: 0`, `index coherents: non`.
- **Correction** : `try/catch` + rollback de l'insertion dans l'index ordonné, comme dans `HybridStorage::put()`.
- **Test corrigé** : `HybridStorage_RollbackOnInjectedException` (`tests/test_hybridstorage.cpp`) ; le test `Audit_C6_ExceptionBetweenIndexesCoveredByHybridTest` sert de renvoi explicite vers ce scénario.

## C7 — Destruction récursive d'une structure profonde

- **Incident** : une chaîne très profonde de `unique_ptr` est détruite récursivement et peut dépasser la pile.
- **Cause** : un appel de destructeur par niveau de la chaîne.
- **Démonstration** : `sensor_audit_demos C7` ; la construction et la destruction sont exécutées dans un processus enfant (`fork`), le parent observe le résultat.
- **Outil** : processus enfant isolé + AddressSanitizer.
- **Résultat observé** : `AddressSanitizer: stack-overflow` dans l'enfant ; le parent rapporte une terminaison anormale (code 1), sans tuer le processus principal.
- **Correction** : destruction itérative (`while (head) head = std::move(head->next);`).
- **Test corrigé** : `Audit_C7_DeepRecursiveDestructionAvoided`.

## C8 — Data race sur un objet partagé

- **Incident** : deux threads incrémentent le même entier sans synchronisation.
- **Cause** : accès concurrent non protégé.
- **Démonstration** : `sensor_audit_demos C8`.
- **Outil** : ThreadSanitizer (build séparé ; ASan ne détecte pas les data races).
- **Résultat observé** : `ThreadSanitizer: data race` sur `sharedCounter` dans l'opérateur `++`.
- **Correction** : `std::mutex` + `std::lock_guard` (ou confinement mono-thread).
- **Test corrigé** : `Audit_C8_DataRacePreventedWithMutex` (2 threads × 10 000 incréments, résultat déterministe 20 000).

## Synthèse des outils

| Cas | Démo isolée | Outil principal | Résultat attendu | Test corrigé |
|---|---|---|---|---|
| C1 | `C1` | `_GLIBCXX_DEBUG` | itérateur singulier / abort | `Audit_C1_MapEraseIteratorSafePattern` |
| C2 | `C2` | `_GLIBCXX_DEBUG` | itérateur singulier après rehash | `Audit_C2_UnorderedMapRehashInvalidation` |
| C3 | `C3` | ASan | use-after-free | `Audit_C3_ObserverPointerLifetime` |
| C4 | `C4` | LSan | fuite du cycle | `Audit_C4_SharedPtrCycle` |
| C5 | `C5` | ASan | use-after-free de la ressource PMR | `Audit_C5_PmrResourceLifetime` |
| C6 | `C6` | exécution normale | index incohérents | `HybridStorage_RollbackOnInjectedException` |
| C7 | `C7` | enfant isolé + ASan | stack-overflow dans l'enfant | `Audit_C7_DeepRecursiveDestructionAvoided` |
| C8 | `C8` | TSan | data race | `Audit_C8_DataRacePreventedWithMutex` |

## Garanties

- Les 69 tests CTest restent la seule suite exécutée automatiquement.
- Aucun scénario volontairement incorrect n'est présent dans `sensor_app` ni dans `sensor_tests`.
- Les démonstrations sont dans un exécutable séparé, chaque cas étant lancé individuellement.
- Les outils non disponibles sur la machine sont signalés explicitement ; ASan/UBSan, LSan et TSan ont été exécutés ici.
