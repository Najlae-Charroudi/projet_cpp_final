# Ajouts au rapport technique (version v4)

**Fichier :** `docs/report/ajouts_rapport_v4.md`  
**Objet :** éléments nouveaux validés à insérer dans `rapport_technique_final_v3.pdf` (ou ses sources LaTeX/Markdown) par l'auteur du rapport.  
**Contrainte :** ce fichier n'ajoute, ne modifie ni ne supprime aucun passage du rapport existant. Il fournit uniquement des blocs prêts à copier-coller, avec les repères de chapitre/section pour le collage.

---

## 1. Repères de collage (chapitre / section du rapport existant)

| Bloc | Contenu | Repère suggéré (chapitre / section) | Action |
|------|---------|-------------------------------------|--------|
| A | Mise à jour des tests 82 → 87 | Chapitre 6, §6.3 *Tests automatisés* (actuellement Table 5, p. 13) | Remplacer / actualiser Table 5 |
| B | Cas mémoire isolés C1, C2, C3, C6 | Chapitre 4, nouveau sous-section §4.5 après §4.4 (ou §4.3.1 juste après §4.3 *HybridStorage*) | Insérer nouveau texte + tableau |
| C | Allocateurs `std::pmr` (benchmark_pmr.csv) | Chapitre 7, nouveau sous-section §7.6 après §7.5 *Limites* | Insérer nouveau texte + tableau |
| D | Diagramme de séquence `HybridStorage::put` | Chapitre 4, §4.3 *HybridStorage* (après le paragraphe rollback) ou nouveau §4.3.1 | Insérer référence à `docs/uml_sequence_insert.png` |
| E | Correctif `StorageFactory::create` (accolades/syntaxe) | Chapitre 5, §5.2 *Factory* (Listing 4) | Remplacer Listing 4 par la version corrigée ci-dessous |

> Le chemin relatif de l'image, depuis `docs/report/` où est compilé le rapport, est `../uml_sequence_insert.png`.

---

## 2. Bloc A — Mise à jour des tests (82 → 87)

**Où coller :** Chapitre 6, §6.3 *Tests automatisés*, en remplacement de la Table 5 existante (ou en note complémentaire immédiatement après).

**Texte à insérer :**

> La suite de tests automatisés contient désormais **87 cas**, tous réussis dans les configurations Debug, Release et ASan+UBSan (code de retour 0, `ctest` vert). Le tableau ci-dessous actualise les résultats précédemment publiés (82 cas).
>
> **Table 5bis — Résultats des tests automatisés (version actualisée)**
>
> | Configuration | Tests | Succès | Échecs |
> |---------------|-------|--------|--------|
> | Debug | 87 | 87 | 0 |
> | Release | 87 | 87 | 0 |
> | ASan + UBSan | 87 | 87 | 0 |
>
> La vérification TSan n'a pas été ré-exécutée dans cette session (binaire `build-tsan/sensor_tests` présent mais non relancé) ; elle ne peut donc pas être affirmée sans une exécution supplémentaire.
>
> Les 5 tests ajoutés couvrent les cas mémoire isolés C1, C2, C3, C6 (§4.5) et la durée de vie d'une ressource PMR survivant à son conteneur (§5.5bis). Aucun comportement indéfini ne subsiste dans le chemin de test par défaut (`sensor_tests` / `ctest` retourne 0).

---

## 3. Bloc B — Cas mémoire isolés C1, C2, C3, C6

**Où coller :** Chapitre 4, nouveau sous-section **§4.5 Cas mémoire isolés et validation (C1, C2, C3, C6)** placé après §4.4 *Tableau comparatif* (ou en §4.3.1 juste après §4.3 *HybridStorage*).

**Texte à insérer :**

> ## 4.5 Cas mémoire isolés et validation (C1, C2, C3, C6)
>
> Quatre cas d'incidents mémoire ont été reproduits et corrigés dans des tests isolés, sans modifier le comportement de `sensor_app` ni le contrat public de `IStorage`. Les versions volontairement fautives ne sont exécutées que sur demande, via l'option CLI `--demo-bad=Cx` de `sensor_tests`, et jamais par la suite CTest par défaut.
>
> **C1 — Itérateur utilisé après `erase` (std::map).**  
> *Cause :* `data.erase(it)` invalide `it` ; le dereferencer ensuite est un comportement indéfini.  
> *Correction :* `it = data.erase(it);` pour récupérer l'itérateur valide suivant.  
> *Preuve :* test `Memory_C1_MapEraseIteratorSafePattern` vérifie le parcours et la suppression en sécurité sans invalidation (87/87, ASan+UBSan vert).
>
> **C2 — Itérateur de `std::unordered_map` invalidé par `rehash`.**  
> *Cause :* conserver un itérateur à travers des insertions déclenchant un `rehash()` invalide cet itérateur.  
> *Correction :* ne pas retenir d'itérateur à travers une opération pouvant rehasher ; accéder par clé (`find`) et posséder les objets via `std::unique_ptr` (adresses stables).  
> *Preuve :* test `Memory_C2_UnorderedMapRehashInvalidation` force un rehash (changement de `bucket_count()`), puis vérifie l'accès par clé et la validité des objets possédés.
>
> **C3 — Pointeur observateur utilisé après destruction de son objet.**  
> *Cause :* un pointeur brut `SensorRecord*` (index observateur secondaire, comme dans l'index `hashIndex_` de `HybridStorage`) pointe vers un objet détruit (use-after-free).  
> *Correction :* `HybridStorage::erase()` et `clear()` vident l'index observateur (`hashIndex_`) avant/après indépendamment de la destruction des objets propriétaires (`orderedOwner_`), de sorte qu'aucun pointeur pendant ne subsiste.  
> *Preuve :* la démo fautive isolée `--demo-bad=C3` est détectée par AddressSanitizer (`heap-use-after-free`, `sensor::SensorData::isValid()` sur mémoire libérée, code de sortie 1). Le test corrigé `Memory_C3_ObserverPointerLifetime` vérifie qu'après `erase()` et `clear()`, `contains()`/`get()` sont vides et `validate()` reste vrai.
>
> **C6 — Exception entre insertion dans deux index (`HybridStorage`).**  
> *Cause :* une exception levée entre l'insertion dans `orderedOwner_` (propriétaire) et l'insertion dans `hashIndex_` (observateur) laisse les index incohérents sans rollback.  
> *Correction :* le point d'extension `onBeforeHashInsert(id)` permet d'injecter l'exception ; le `catch` effectue `orderedOwner_.erase(insertedIt)` puis relance l'exception.  
> *Preuve :* test `Memory_C6_ExceptionBetweenIndexesRollback` vérifie que `size()` est inchangé, que la clé n'est pas présente, et que `validate()` retourne `true` après l'exception.
>
> **Résultat global :** les 4 tests corrigés (`Memory_C1…`, `Memory_C2…`, `Memory_C3…`, `Memory_C6…`) font partie des 87 tests passant en Debug, Release et ASan+UBSan.

---

## 4. Bloc C — Allocateurs `std::pmr` (benchmark_pmr.csv)

**Où coller :** Chapitre 7, nouveau sous-section **§7.6 Comparatif des allocateurs `std::pmr`** placé après §7.5 *Limites*.

**Texte à insérer :**

> ## 7.6 Comparatif des allocateurs `std::pmr`
>
> Un benchmark dédié compare trois allocateurs sur 10 000 et 100 000 entrées (7 répétitions, médiane et écart-type), en mode Release sans sanitizers. Les mesures portent sur l'insertion, la lecture et la destruction d'un conteneur PMR équivalent, en instrumentant les allocations via `InstrumentedPmrResource` (ressource PMR chargée de compter les allouations/désallouations). Les résultats bruts sont exportés dans `results/benchmark_pmr.csv`.
>
> **Table 7 — Allocateurs `std::pmr` (médiane, écart-type, allocations, octets, amont, RSS)**
>
> | Allocateur | Taille | Médiane (ms) | Écart-type (ms) | Allocs conteneur | Désallocs conteneur | Octets cumulés | Octets actifs | Allocs amont (upstream) | Désallocs amont | Octets amont | RSS delta (kB) |
> |------------|--------|--------------|-----------------|------------------|---------------------|----------------|---------------|-------------------------|-----------------|--------------|----------------|
> | `new_delete` | 10 000 | 1,820 | 0,095 | 10 010 | 10 010 | 558 816 | 0 | 10 010 | 10 010 | 558 816 | 0 |
> | `unsynchronized_pool` | 10 000 | 1,536 | 0,182 | 10 010 | 10 010 | 558 816 | 0 | 29 | 7 | 723 624 | 0 |
> | `monotonic_buffer` | 10 000 | 0,712 | 0,920 | 10 010 | 10 010 | 558 816 | 0 | 2 | 0 | 1 200 128 | 0 |
> | `new_delete` | 100 000 | 84,519 | 15,051 | 100 014 | 100 014 | 6 726 480 | 0 | 100 014 | 100 014 | 6 726 480 | 0 |
> | `unsynchronized_pool` | 100 000 | 51,338 | 9,834 | 100 014 | 100 014 | 6 726 480 | 0 | 40 | 12 | 7 727 064 | 0 |
> | `monotonic_buffer` | 100 000 | 28,442 | 22,251 | 100 014 | 100 014 | 6 726 480 | 0 | 2 | 0 | 12 000 128 | 0 |
>
> *Source : `results/benchmark_pmr.csv` (généré par `./build-release/sensor_benchmarks`). Les valeurs `median_ns` et `stddev_ns` du CSV (en nanosecondes) ont été converties en millisecondes pour ce tableau.*
>
> **Interprétation :**  
> — `new_delete` effectue une allocation système par nœud (upstream = allocs conteneur), ce qui explique son coût élevé à grande échelle.  
> — `unsynchronized_pool` mutualise les allocations : seulement 29 à 40 appels amont pour 100 000 entrées, réduisant le temps (51 ms) mais conservant une empreinte amont plus élevée (7,7 Mo) due aux blocs de pool pré-alloués.  
> — `monotonic_buffer` est le plus rapide à 10 000 (0,7 ms) avec seulement 2 allocs amont, mais moins efficace à 100 000 (28 ms) car le buffer unique doit être réalloué quand il est plein ; il consomme 12 Mo d'amont.  
> — Le delta RSS mesuré par itération est de 0 kB (variation non mesurable sur la courte portée du benchmark).
>
> Une ressource PMR survivant à son conteneur ne produit pas de use-after-free (test `Pmr_ResourceOutlivesContainer`, inclus dans les 87/87).

---

## 5. Bloc D — Diagramme de séquence `HybridStorage::put`

**Où coller :** Chapitre 4, §4.3 *HybridStorage*, immédiatement après le paragraphe décrivant le rollback (ou comme nouvelle sous-section §4.3.1).

**Texte à insérer :**

> **Figure X — Diagramme de séquence d'insertion `HybridStorage::put(id, record)`.**  
> Le diagramme complet (Mermaid et PlantUML) est disponible dans `docs/uml_sequence_insert.md` ; l'image rendue se trouve à `docs/uml_sequence_insert.png` (chemin relatif depuis `docs/report/` : `../uml_sequence_insert.png`).
>
> Le séquence rappelle les étapes clés :
> 1. Validation `record.isValid()` ;
> 2. Création `std::make_unique<SensorRecord>` et placement dans `orderedOwner_` ;
> 3. Appel du point d'extension `onBeforeHashInsert(id)` ;
> 4. Insertion dans `hashIndex_` ;
> 5. En cas d'exception entre (2) et (4) : rollback par `orderedOwner_.erase(insertedIt)`, puis relance de l'exception, préservant la cohérence des deux index.

**Intégration Markdown (à copier dans le corps du rapport) :**

```markdown
![Diagramme de séquence d'insertion HybridStorage::put](../uml_sequence_insert.png)
```

**Intégration LaTeX (si le rapport est recompilé depuis le .tex) :**

```latex
\begin{figure}[h]
    \centering
    \includegraphics[width=\textwidth]{../uml_sequence_insert.png}
    \caption{Diagramme de séquence d'insertion \texttt{HybridStorage::put} avec rollback sur \texttt{orderedOwner\_.erase(insertedIt)}.}
    \label{fig:uml-sequence-insert}
\end{figure}
```

---

## 6. Bloc E — Correctif `StorageFactory::create` (syntaxe / accolades)

**Où coller :** Chapitre 5, §5.2 *Factory*, remplacement du Listing 4 existant par la version corrigée ci-dessous (uniquement la syntaxe, sans réécrire le chapitre).

**Listing corrigé à insérer :**

```cpp
std::unique_ptr<IStorage> StorageFactory::create(StorageKind kind) {
    switch (kind) {
    case StorageKind::Tree:
        return std::make_unique<TreeStorage>();
    case StorageKind::Hash:
        return std::make_unique<HashStorage>();
    case StorageKind::Hybrid:
        return std::make_unique<HybridStorage>();
    }
    throw std::invalid_argument("StorageFactory : type de stockage inconnu");
}
```

> Ce correctif ne modifie que la présentation typographique du code (accolades et espacement) ; la logique métier de `StorageFactory::create` est inchangée et reste identique à celle de `src/StorageFactory.cpp`.

---

## 7. Note sur la régénération

Ce fichier d'ajouts est destiné à être copié dans le rapport par l'auteur, qui effectuera ensuite les coupes nécessaires (§1.4, Table des matières, figures dupliquées, captures brutes, redondances §7.5/§8.3, etc.) pour viser un document final de **≤ 15 pages**. Aucun fichier C++ ni le PDF `rapport_technique_final_v3.pdf` n'a été modifié.
