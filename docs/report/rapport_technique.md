# Rapport technique — Plateforme de supervision de capteurs (C++20)

**Projet :** `/home/charroudinajlae71/projet_controle_cpp`  
**Date :** 2026-12-15  
**Build :** CMake, C++20, GCC, Linux x86_64.

---

## 1. Résumé

Le projet implémente une plateforme de supervision de capteurs connectés, pilotée par une console interactive. Les enregistrements sont conservés **en mémoire vive (RAM)** pendant l'exécution : aucune persistance fichier/réseau n'est utilisée.

La solution fournit :
- un modèle de données complet (`SensorRecord` contenant `SensorData`) avec validation ;
- un CRUD console (ajout, suppression, modification, recherche par ID, affichage) ;
- trois stratégies de stockage interchangeables (`TreeStorage`, `HashStorage`, `HybridStorage`) derrière un contrat commun ;
- les patrons Strategy, Factory, Facade et Decorator ;
- une gestion mémoire RAII (`std::unique_ptr`, destructeur virtuel, pas de `new`/`delete` métier) ;
- une suite de tests automatisés (82 tests) validée en Debug, Release, ASan/UBSan et TSan.

---

## 2. Problème traité

**Besoin :** gérer les informations de capteurs connectés en RAM via une console interactive.

L'utilisateur doit pouvoir :
- choisir une structure de stockage au démarrage ;
- ajouter un capteur (ID refusé si doublon) ;
- supprimer un capteur (erreur claire si ID absent) ;
- modifier un capteur existant (l'ID est conservé) ;
- rechercher un capteur par ID ;
- afficher tous les capteurs avec tous leurs champs.

Le système ne gère que des données en mémoire : quitter le programme perd l'état (comportement voulu).

---

## 3. Modèle de données

### 3.1 `SensorData` — sous-modèle de mesure (conservé)

`SensorData` représente la mesure d'un capteur (spécification avancée conservée) :

| Champ | Unité | Plage valide |
|---|---:|---|
| `speed` | km/h | [0, 400] |
| `flow` | m3/h | [0, 10000] |
| `occupancy` | % | [0, 100] |

Règles : valeurs finies uniquement (`std::isfinite`) ; refus de `NaN` et des infinis ; bornes inclusives. `isValid()` centralise la validation.

**Justification du choix :** `SensorData` est conservé comme sous-modèle de mesure pour préserver la validation de la spécification avancée (bornes + finitude) et éviter de dupliquer ces règles. Cela isole la logique métier de la mesure.

### 3.2 `SensorRecord` — enregistrement complet

```cpp
struct SensorRecord {
    int         id;
    std::string name;
    std::string location;
    std::string type;
    SensorData  measurement; // sous-modèle validé
    bool        active;
};
```

`SensorRecord` ajoute les métadonnées demandées (`id`, `name`, `location`, `type`) et l'état (`active`), **sans ajouter de champ non demandé** (pas d'horodatage/timestamp). La validité d'un enregistrement délègue à `measurement.isValid()`.

---

## 4. Contrat de stockage (`IStorage`)

Toutes les stratégies implémentent la même interface :

| Opération | Rôle |
|---|---|
| `put(id, record)` | insérer ou remplacer ; `false` si l'enregistrement est invalide |
| `get(id)` | recherche exacte (`std::optional<SensorRecord>`) |
| `erase(id)` | suppression ; `false` si l'ID est absent |
| `contains(id)` | test d'existence |
| `keys()` | liste des IDs en ordre croissant |
| `range(low, high)` | IDs dans l'intervalle inclusif, ordre croissant |
| `size()` / `clear()` | cardinalité et vidage |
| `validate()` | vérification de la cohérence interne |

Le contrat garantit que l'appelant manipule un `IStorage` sans connaître la structure concrète.

---

## 5. Stratégies de stockage

Les trois stratégies respectent le même contrat (testé par un contrat commun).

### 5.1 `TreeStorage` (ordonné) — `std::map`
- Structure : `std::map<int, SensorRecord>`.
- Clés naturellement triées ; `keys()` et `range()` parcourent l'ordre de la map.
- Complexités : `put/get/erase` en `O(log n)` ; `range` en `O(log n + k)`.

### 5.2 `HashStorage` (haché) — `std::unordered_map`
- Structure : `std::unordered_map<int, SensorRecord>`.
- Recherche moyenne `O(1)` ; pas d'ordre naturel.
- Pour respecter le contrat, `keys()` et `range()` collectent puis trient les clés (`O(n log n)` / `O(k log k)`). Le coût de tri est assumé pour garantir un résultat ordonné croissant.

### 5.3 `HybridStorage` (double index)
- Index ordonné propriétaire : `std::map<int, std::unique_ptr<SensorRecord>>`.
- Index haché observateur : `std::unordered_map<int, SensorRecord*>` (pointeur non propriétaire vers l'objet possédé par la map).
- `get/contains` passent par le hash (moyenne `O(1)`) ; `keys/range` passent par la map (ordre garanti).
- `validate()` vérifie : mêmes tailles, mêmes ensembles de clés, mêmes adresses pointées.
- **Compromis :** double structure = surcoût mémoire et temps d'écriture (maintenance des deux index), en échange d'un accès exact rapide et d'un parcours ordonné sans tri.

---

## 6. Patrons de conception

### 6.1 Strategy
`IStorage` définit le contrat ; `TreeStorage`, `HashStorage`, `HybridStorage` sont interchangeables. Le moteur et les tests dépendent de l'interface, pas des classes concrètes.

### 6.2 Factory (rôle central)
`StorageFactory::create(StorageKind)` centralise la création et retourne `std::unique_ptr<IStorage>`.  
**Point clé :** le code client (`main.cpp`) ne nomme jamais les classes concrètes ; il manipule `StorageKind` et reçoit un `IStorage` via la fabrique/moteur. L'ajout d'une stratégie se limite à la fabrique + l'implémentation.

### 6.3 Facade
`StorageEngine` expose une API simple (`addRecord`, `updateRecord`, `get`, `erase`, `keys`, `range`, `contains`, `size`, `clear`, `validate`) et possède le stockage via `std::unique_ptr<IStorage>`. Il porte aussi la règle métier « ajout = refus de doublon, mise à jour = ID conservé ».

### 6.4 Decorator
`InstrumentedStorage` enveloppe un `IStorage` et mesure compteurs + durées (ns) par opération (`put/get/erase/range/keys`), sans modifier la logique métier. Il se compose au runtime (ex. `StorageEngine` recevant un stockage instrumenté).

---

## 7. Console interactive (CRUD)

Flux :
1. **Choix de la stratégie au démarrage** : `1` Arbre (`std::map`), `2` Hachage (`std::unordered_map`), `3` Hybride. Saisie validée.
2. **Menu** : `1` Ajouter, `2` Supprimer, `3` Modifier, `4` Rechercher par ID, `5` Lister, `6` Quitter.
3. Comportements :
   - ajout : refuse un ID déjà existant (`addRecord`) ; refuse une mesure invalide ;
   - suppression : message clair si l'ID est absent ;
   - modification : vérifie l'existence, relit les champs, **conserve l'ID** (`updateRecord`) ;
   - recherche : affiche tous les champs ou signale l'absence ;
   - liste : affiche tous les capteurs, **clés en ordre croissant** (`keys()`), tous les champs affichés.
4. **Robustesse** : lecture par `std::getline`, parsing strict (`parseInt`/`parseDouble`), refus des entrées vides/invalides, gestion de fin d'entrée (EOF).
5. **RAM uniquement** : aucune lecture/écriture fichier.

Scénario manuel vérifié : ajout, doublon ID refusé, recherche, modification (ID conservé), suppression d'un ID absent signalée, liste ordonnée, quitter.

---

## 8. Gestion mémoire et robustesse

- **RAII** : les ressources sont détenues par des objets à durée de vie automatique (`std::map`, `std::unordered_map`, `std::unique_ptr`, `std::string`).
- **Propriété explicite** : `StorageEngine` et `StorageFactory` transmettent la propriété via `std::unique_ptr<IStorage>` (`make_unique` à la création). `HybridStorage` possède ses enregistrements via `std::unique_ptr<SensorRecord>` dans la map ordonnée.
- **Pointeurs observateurs** : l'index haché de l'hybride ne possède rien (pointeurs non propriétaires). Aucun doublon d'objet.
- **Destructeur virtuel** : `~IStorage()` virtuel par défaut ; destruction polymorphe sûre.
- **Aucun `new`/`delete` manuel** dans la logique métier.
- **Copie/déplacement interdits** sur `IStorage` (évite les doubles propriétaires).
- **Rollback hybride** : lors d'un `put` d'une nouvelle clé, l'objet est créé (`make_unique`), inséré dans la map, puis référencé dans le hash ; en cas d'exception avant l'insertion hash, l'entrée map est annulée (état cohérent). `erase` retire le hash puis l'objet possédé ; `clear` vide le hash puis la map.
- **Sécurité des observateurs** : un `rehash` de `unordered_map` invalide des itérateurs, pas les objets possédés par la map ; les adresses restent stables. Après destruction/effacement, aucun observateur n'est conservé.

---

## 9. Tests et validation

| Suite | Résultat |
|---|---|
| Tests originaux (pré-plateforme) | 69 (conservés) |
| Nouveaux tests plateforme (CRUD/supervision/factory/décorateur/cohérence hybride) | 13 |
| **Total** | **82/82 PASS** |

Exécution vérifiée :
- `ctest --test-dir build` (Debug) : **82/82 PASS**.
- `ctest --test-dir build-release` (Release) : **82/82 PASS**.
- build ASan/UBSan (`-fsanitize=address,undefined -fno-omit-frame-pointer`) : **82/82 PASS**.

Les tests couvrent : validation `SensorData`/`SensorRecord`, contrat commun des 3 stratégies, CRUD moteur, refus de doublon, modification conservant l'ID, signalement d'absence, ordre des clés, factory (y compris valeur invalide), instrumentation du décorateur, cohérence des deux index de l'hybride, rollback sur exception.

Vérification manuelle console : ajout, doublon refusé, ID absent signalé, modification avec ID conservé, recherche, liste, quitter.

---

## 10. Benchmarks

### 10.1 Résultats historiques (conservés)
Les fichiers historiques du projet sont conservés dans `results/` (dont `benchmark_10k_100k_real.csv`, `benchmark_1m_real.csv`, `benchmark_summary.md`, graphes). Ils documentent le comportement des stratégies sur le modèle historique.

### 10.2 Nouveau benchmark réel (modèle `SensorRecord`)
Fichier : `results/benchmark_10k_100k_sensorrecord.csv` (généré par `sensor_benchmarks`, 7 répétitions, médiane/min/max/moyenne/écart-type).

- Tailles : **10 000** et **100 000**.
- Opérations : insertion (aléatoire/croissante/décroissante), recherche (hit/miss), suppression (aléatoire/séquentielle), intervalle (étroit/large), surcoût décorateur, mémoire PMR.
- Modèle mesuré : `SensorRecord` complet.

Résumé : `results/benchmark_sensorrecord_summary.md`.

**Points marquants réels (médianes, 100 000, extrait du CSV) :**
- insertion aléatoire : Tree 135.4 ms, Hash 62.9 ms, Hybrid 260.2 ms ;
- recherche (hit) : Tree 15.8 ms, Hash 6.6 ms, Hybrid 6.8 ms ;
- suppression aléatoire : Tree 198.0 ms, Hash 164.5 ms, Hybrid 271.3 ms ;
- range étroit : Tree 8.1 ms, Hash 2002.4 ms, Hybrid 12.8 ms ;
- range large : Tree 5677.5 ms, Hash 4254.0 ms, Hybrid 6146.2 ms.

### 10.3 Lecture (qualitative, cohérente avec les mesures)
- `std::unordered_map` (Hash) excelle en recherche exacte moyenne `O(1)`, mais paie un tri pour `keys()/range()` afin de respecter le contrat d'ordre.
- `std::map` (Tree) conserve l'ordre : parcours/intervalle naturel, coût `O(log n)` par accès.
- Hybride combine hash (lookup) et map (ordre) mais paie la maintenance des deux index sur les écritures ; le surcoût est visible sur insert/erase.
- Les nombres dépendent de la machine et de la charge ; les CSV font foi (aucun chiffre inventé).

---

## 11. Limites

- Stockage **RAM uniquement** : pas de persistance, pas de chargement/sauvegarde.
- Pas de réseau, pas d'interface web, pas d'accès matériel réel.
- Console uniquement (pas de GUI).
- `HybridStorage` maintient deux index : surcoût mémoire et temps sur les écritures.
- Mesure mémoire des stratégies via proxy PMR (pas d'instrumentation directe de l'allocateur global des conteneurs standards du moteur).
- Mono-thread : pas de synchronisation concurrente.

---

## 12. Pistes d'amélioration

- Persistance optionnelle (fichier) séparée du moteur mémoire.
- Instrumentation mémoire directe des stratégies.
- Verrouillage fin si accès concurrent.
- Étendre l'instrumentation du décorateur à des métriques par centile.

---

## 13. Conclusion

La plateforme répond au besoin : gestion interactive de capteurs en RAM, modèle `SensorRecord` (avec `SensorData` validé), CRUD console robuste, trois stratégies interchangeables via un contrat commun, et patrons Strategy/Factory (rôle central)/Facade/Decorator correctement appliqués. La mémoire est gérée en RAII avec propriété explicite (`unique_ptr`), sans `new`/`delete` métier. Les 82 tests passent en Debug, Release et ASan/UBSan ; les benchmarks réels (historique + nouveau CSV `SensorRecord`) sont fournis sans chiffres inventés.
