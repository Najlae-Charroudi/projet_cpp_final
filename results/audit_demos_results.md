# Résultats d'exécution des démonstrations d'audit C1-C8

Ces résultats proviennent de l'exécutable isolé `sensor_audit_demos`. Ils ne sont pas exécutés par CTest.

## Build utilisé

```bash
cmake -S . -B /tmp/opencode/audit-demos-asan \
  -DCMAKE_BUILD_TYPE=Debug \
  -DSENSOR_BUILD_AUDIT_DEMOS=ON \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -g"
cmake --build /tmp/opencode/audit-demos-asan -j2 --target sensor_audit_demos
```

C1 et C2 utilisent `_GLIBCXX_DEBUG` (ajouté par CMake avec GCC). C8 utilise un build séparé ThreadSanitizer.

## Synthèse

| Cas | Commande | Code de sortie | Observation |
|---|---|---:|---|
| C1 | `sensor_audit_demos C1` | 134 | `attempt to dereference a singular iterator` |
| C2 | `sensor_audit_demos C2` | 134 | `attempt to dereference a singular iterator` après rehash |
| C3 | `sensor_audit_demos C3` | 1 | `AddressSanitizer: heap-use-after-free` |
| C4 | `sensor_audit_demos C4` | 1 | `AddressSanitizer: 192 byte(s) leaked in 2 allocation(s)` |
| C5 | `sensor_audit_demos C5` | 1 | `AddressSanitizer: heap-use-after-free` |
| C6 | `sensor_audit_demos C6` | 0 | index ordonné 1, index hash 0, `coherents: non` |
| C7 | `sensor_audit_demos C7` | 0 | enfant : `AddressSanitizer: stack-overflow` ; parent : terminaison anormale |
| C8 | `sensor_audit_demos C8` (TSan) | 66 | `ThreadSanitizer: data race` |

## Extraits observés

### C1

```text
[C1] iterateur utilise apres erase sur std::map
Error: attempt to dereference a singular iterator.
```

### C2

```text
[C2] iterateur de unordered_map utilise apres rehash
[C2] bucket_count apres insertions: ...
Error: attempt to dereference a singular iterator.
```

### C3

```text
[C3] pointeur observe apres destruction de son objet
ERROR: AddressSanitizer: heap-use-after-free
```

### C4

```text
[C4] cycle de propriete shared_ptr -> shared_ptr
[C4] portee terminee; LeakSanitizer doit signaler le cycle
SUMMARY: AddressSanitizer: 192 byte(s) leaked in 2 allocation(s).
```

### C5

```text
[C5] ressource PMR detruite avant son conteneur
ERROR: AddressSanitizer: heap-use-after-free
```

### C6

```text
[C6] exception entre les deux index sans rollback
[C6] exception: echec simule avant l'insertion dans l'index hache
[C6] taille index ordonne: 1
[C6] taille index hache: 0
[C6] index coherents: non
```

### C7

```text
[C7] destruction recursive profonde (processus enfant isole)
ERROR: AddressSanitizer: stack-overflow
[C7] terminaison anormale (code 1: crash ou stack-overflow rapporte par le sanitizer)
```

### C8

```text
[C8] data race sur un compteur partage
WARNING: ThreadSanitizer: data race
SUMMARY: ThreadSanitizer: data race ... audit_demos.cpp ... in operator()
```

## Tests corrigés associés

| Cas | Test corrigé |
|---|---|
| C1 | `Audit_C1_MapEraseIteratorSafePattern` |
| C2 | `Audit_C2_UnorderedMapRehashInvalidation` |
| C3 | `Audit_C3_ObserverPointerLifetime` |
| C4 | `Audit_C4_SharedPtrCycle` |
| C5 | `Audit_C5_PmrResourceLifetime` |
| C6 | `HybridStorage_RollbackOnInjectedException` |
| C7 | `Audit_C7_DeepRecursiveDestructionAvoided` |
| C8 | `Audit_C8_DataRacePreventedWithMutex` |

La suite normale reste exécutée par CTest : **69/69 PASS**.
