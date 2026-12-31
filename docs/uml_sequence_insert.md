# Diagramme de séquence UML — `HybridStorage::put(id, record)`

Ce diagramme reflète fidèlement l'implémentation de `include/sensor/HybridStorage.hpp` et `src/HybridStorage.cpp`.
Aucun élément n'est inventé : participants, appels, branchements `alt` et rollback correspondent au code réel.

## Participants

- `Client` / `StorageEngine` : appelant de `put(id, record)`.
- `HybridStorage` : stratégie de stockage hybride (`IStorage`).
- `orderedOwner_` (`std::map<int, std::unique_ptr<SensorRecord>>`) : index ordonné propriétaire des objets.
- `hashIndex_` (`std::unordered_map<int, SensorRecord*>`) : index haché, références non propriétaires.
- `onBeforeHashInsert(id)` : point d'extension virtuel (injection d'exception en test).

## Mermaid

```mermaid
sequenceDiagram
    participant Client
    participant SE as StorageEngine
    participant HS as HybridStorage
    participant OO as orderedOwner_ (std::map)
    participant HI as hashIndex_ (std::unordered_map)

    Client->>SE: put(id, record)
    SE->>HS: put(id, record)

    HS->>HS: record.isValid()
    alt enregistrement invalide
        HS-->>SE: return false
    else enregistrement valide
        HS->>HS: stored = record; stored.id = id
        HS->>OO: find(id)
        alt cle deja presente (mise a jour)
            HS->>OO: *(it->second) = stored
            HS-->>SE: return true
        else cle absente (insertion)
            HS->>HS: std::make_unique<SensorRecord>(stored)
            HS->>OO: emplace(id, std::move(owned))
            alt echec d'insertion (doublon concurrent)
                HS-->>SE: return false
            else insertion reussie
                HS->>HS: onBeforeHashInsert(id)
                alt exception levee par le hook
                    HS->>OO: erase(insertedIt)  // rollback
                    HS-->>SE: throw  // exception relancee
                else pas d'exception
                    HS->>HI: emplace(id, rawPointer)
                    HS-->>SE: return true
                end
            end
        end
    end
```

## PlantUML

```plantuml
@startuml
title HybridStorage::put(id, record) — Insertion
participant "Client" as Client
participant "StorageEngine" as SE
participant "HybridStorage" as HS
participant "orderedOwner_ (std::map)" as OO
participant "hashIndex_ (std::unordered_map)" as HI

Client -> SE : put(id, record)
SE -> HS : put(id, record)

HS -> HS : record.isValid()
alt Enregistrement invalide
    HS --> SE : return false
else Enregistrement valide
    HS -> HS : stored = record; stored.id = id
    HS -> OO : find(id)
    alt Cle deja presente (mise a jour)
        HS -> OO : *(it->second) = stored
        HS --> SE : return true
    else Cle absente (insertion)
        HS -> HS : std::make_unique<SensorRecord>(stored)
        HS -> OO : emplace(id, std::move(owned))
        alt Echec d'insertion (doublon concurrent)
            HS --> SE : return false
        else Insertion reussie
            HS -> HS : onBeforeHashInsert(id)
            alt Exception levee par le hook
                HS -> OO : erase(insertedIt)  // rollback
                HS --> SE : throw  // exception relancee
            else Pas d'exception
                HS -> HI : emplace(id, rawPointer)
                HS --> SE : return true
            end
        end
    end
end
@enduml
```

## Notes sur le comportement

1. **Validation** : `record.isValid()` est vérifié en premier ; un enregistrement invalide retourne `false` sans modification.
2. **Mise à jour** : si la clé existe déjà dans `orderedOwner_`, le contenu est remplacé en place (`*(it->second) = stored`) ; l'adresse de l'objet ne change pas, donc `hashIndex_` reste valide.
3. **Insertion** : l'objet est alloué avec `std::make_unique<SensorRecord>` puis transféré dans `orderedOwner_` via `emplace`.
4. **Hook** : `onBeforeHashInsert(id)` est appelé entre les deux insertions ; c'est le point d'injection d'exception pour les tests.
5. **Rollback** : si une exception est levée (par le hook ou par `hashIndex_.emplace`), l'entrée créée dans `orderedOwner_` est retirée avec `orderedOwner_.erase(insertedIt)` et l'exception est relancée, préservant la cohérence des deux index.
6. **Réussite** : `hashIndex_.emplace(id, rawPointer)` stocke le pointeur brut non propriétaire, puis `put` retourne `true`.

## Export PNG (PlantUML)

`plantuml` et `dot` (Graphviz) sont disponibles sur ce système.

```bash
plantuml -png docs/uml_sequence_insert.md
```

Ce produit `docs/uml_sequence_insert.png` à partir du bloc PlantUML contenu dans le fichier Markdown. (PlantUML extrait automatiquement les blocs `@startuml`/`@enduml` embarqués dans un `.md`.)

Mermaid nécessite `mmdc` (Mermaid CLI), non installé ici ; le bloc Mermaid reste toutefois exploitable dans tout rendu supportant Mermaid (GitHub, GitLab, etc.).
