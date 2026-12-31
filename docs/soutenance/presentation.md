# Plateforme de supervision de capteurs (C++20)

> Soutenance — projet de contrôle C++  
> Support de présentation (structure slide-friendly). Code : `/home/charroudinajlae71/projet_controle_cpp`

---

## 1. Contexte et problème
- Des capteurs connectés produisent des mesures (vitesse, débit, occupation).
- **Problème :** gérer les informations de ces capteurs **en mémoire vive (RAM)** via une console interactive.
- Objectif : ajouter / supprimer / modifier / rechercher / lister des capteurs, de façon fiable.
- Contrainte : pas de persistance, pas de réseau, pas d'IHM graphique.

---

## 2. Objectifs
- Modéliser un capteur complet avec validation des mesures.
- Fournir un CRUD console robuste (RAM uniquement).
- Proposer 3 structures de stockage interchangeables.
- Appliquer Strategy, Factory (rôle central), Facade, Decorator.
- Garantir la sécurité mémoire (RAII, `unique_ptr`, pas de `new/delete`).
- Valider par tests (82) et benchmarks réels.

---

## 3. Modèle de données — `SensorData` (mesure)
Sous-modèle conservé pour préserver la validation de la spécification avancée :

| Champ | Unité | Plage valide |
|---|---:|---|
| `speed` | km/h | [0, 400] |
| `flow` | m3/h | [0, 10000] |
| `occupancy` | % | [0, 100] |

- Valeurs **finies** uniquement (`std::isfinite`) : `NaN` / infinis refusés.
- `isValid()` centralise la règle → pas de duplication.

**Pourquoi le garder ?** Isoler la validation métier de la mesure, réutilisable et testée.

---

## 4. Modèle de données — `SensorRecord` (enregistrement)
```cpp
struct SensorRecord {
    int         id;
    std::string name;
    std::string location;
    std::string type;
    SensorData  measurement; // mesure validée
    bool        active;
};
```
- Ajoute les métadonnées demandées + l'état `active`.
- **Aucun champ non demandé** (pas de timestamp).
- `record.isValid()` délègue à `measurement.isValid()`.

---

## 5. Console interactive — parcours utilisateur
1. **Démarrage : choix de la stratégie**
   - `1` Arbre (`TreeStorage` / `std::map`)
   - `2` Hachage (`HashStorage` / `std::unordered_map`)
   - `3` Hybride (`HybridStorage`)
2. **Menu** : 1. Ajouter  2. Supprimer  3. Modifier  4. Rechercher (ID)  5. Lister  6. Quitter
3. **Robustesse** : saisie ligne à ligne (`getline`), parsing strict, messages d'erreur clairs.
4. **RAM uniquement** : rien n'est écrit sur disque.

---

## 6. CRUD — règles métier
- **Ajouter** : refuse un ID dupliqué ; refuse une mesure invalide.
- **Supprimer** : signale clairement si l'ID est absent.
- **Modifier** : l'ID est **conservé** ; les autres champs/mesure/état sont mis à jour.
- **Rechercher** : par ID ; affiche tous les champs ou signale l'absence.
- **Lister** : tous les capteurs, tous les champs, **IDs en ordre croissant**.
- Scénario manuel vérifié : ajout, doublon refusé, absence signalée, modification (ID conservé), liste, quitter.

---

## 7. Contrat commun — `IStorage` (Strategy)
Interface unique pour les 3 stratégies :
- `put(id, record)`, `get(id)`, `erase(id)`, `contains(id)`
- `keys()` (ordre croissant), `range(low, high)` (inclusif, ordre croissant)
- `size()`, `clear()`, `validate()`

➡️ Le code appelant dépend du **contrat**, pas d'une structure concrète.

---

## 8. Les 3 stratégies
| Stratégie | Structure | Atout | Compromis |
|---|---|---|---|
| `TreeStorage` | `std::map<int, SensorRecord>` | ordre naturel, range efficace | accès `O(log n)` |
| `HashStorage` | `std::unordered_map<int, SensorRecord>` | lookup moyen `O(1)` | tri nécessaire pour `keys/range` |
| `HybridStorage` | `map<int, unique_ptr<Record>>` + `unordered_map<int, Record*>` | lookup rapide + ordre | double index = surcoût écriture/mémoire |

- Hash respecte le contrat en triant les clés à la sortie (coût assumé, résultat ordonné).
- Hybride : `get` via hash, `keys/range` via map.

---

## 9. Patrons de conception (ce qu'ils apportent)
- **Strategy** : `IStorage` + 3 implémentations interchangeables.
- **Factory (rôle central)** : `StorageFactory::create(StorageKind)` → `unique_ptr<IStorage>`.
  - le client (`main`) **ne nomme jamais** les classes concrètes ; il choisit un `StorageKind`.
  - point unique de création / extension.
- **Facade** : `StorageEngine` — API simple + règle métier (ajout sans doublon, update garde l'ID) ; possède le stockage.
- **Decorator** : `InstrumentedStorage` — compteurs + durées (ns) par opération, sans changer la logique.

---

## 10. Gestion mémoire (RAII / ownership)
- **RAII** : conteneurs STL + `unique_ptr` gèrent la durée de vie.
- `unique_ptr` / `make_unique` pour la propriété (`StorageEngine`, `Factory`, objets `HybridStorage`).
- `~IStorage()` **virtuel** → destruction polymorphe sûre.
- **Aucun `new/delete` manuel** dans la logique métier.
- Copie/déplacement de `IStorage` interdits (pas de double propriétaire).
- Hybride : map = propriétaire, hash = **observateur** (pointeur non propriétaire), aucun doublon d'objet.
- Rollback sur erreur d'insertion hybride (cohérence des 2 index) ; `erase`/`clear` sûrs.

---

## 11. Tests
- **69 tests originaux conservés + 13 nouveaux = 82 tests**.
- **82/82 PASS** en Debug, Release, **ASan/UBSan** et **TSan**.
- Couverture : validation, contrat des 3 stratégies, CRUD, doublon refusé, ID absent, update garde l'ID, ordre des clés, factory, décorateur, cohérence/rollback hybride.
- Scénario console manuel vérifié (doublon, ID manquant, update ID conservé, liste, quit).

---

## 12. Benchmarks (réels, reproductibles)
- **Historiques conservés** dans `results/` (dont 10k/100k/1M, résumé, graphes).
- **Nouveau benchmark réel** (modèle `SensorRecord`) : `results/benchmark_10k_100k_sensorrecord.csv`
  - tailles 10 000 / 100 000, **7 répétitions** (médiane/min/max/moyenne/écart-type).
  - résumé : `results/benchmark_sensorrecord_summary.md`.
- Exemples réels (médiane, 100 000, issus du CSV) :
  - insert random : Tree 135.4 ms / Hash 62.9 ms / Hybrid 260.2 ms
  - lookup hit : Tree 15.8 ms / Hash 6.6 ms / Hybrid 6.8 ms
  - range étroit : Tree 8.1 ms / Hash 2002.4 ms / Hybrid 12.8 ms
- Lecture : hash rapide en lookup, arbre naturel pour l'ordre, hybride paie la double indexation. **Aucun chiffre inventé.**

---

## 13. Limites assumées
- RAM uniquement : pas de persistance / chargement.
- Pas de réseau, pas de web, pas de matériel réel.
- Console uniquement.
- `HybridStorage` : surcoût mémoire/écriture (2 index).
- Mesure mémoire via proxy PMR (pas d'instrumentation globale directe).
- Mono-thread.

---

## 14. Conclusion
- Besoin rempli : supervision de capteurs en RAM, console interactive CRUD.
- Modèle clair : `SensorRecord` + `SensorData` validé (sans champ superflu).
- 3 stratégies interchangeables, contrat commun respecté.
- Patterns appliqués (Factory centrale) ; mémoire sûre (RAII, `unique_ptr`).
- **82/82 tests** OK (Debug/Release/ASan+UBSan/TSan) + benchmarks réels documentés.

**Démo :** `./build/sensor_app` (choisir stratégie → menu CRUD)
