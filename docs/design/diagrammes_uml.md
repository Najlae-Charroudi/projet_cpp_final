# Diagrammes UML

Ce document complète `architecture.md`. Les diagrammes reflètent le modèle `SensorRecord` et la plateforme de supervision.

## 1. Diagramme de classes

```mermaid
classDiagram
    class SensorData {
      +double speed
      +double flow
      +double occupancy
      +isValid() bool
    }

    class SensorRecord {
      +int id
      +string name
      +string location
      +string type
      +SensorData measurement
      +bool active
      +isValid() bool
    }

    class IStorage {
      <<interface>>
      +put(id, record) bool
      +get(id) optional~SensorRecord~
      +erase(id) bool
      +contains(id) bool
      +size() size_t
      +clear() void
      +range(low, high) vector~int~
      +keys() vector~int~
      +validate() bool
    }

    class TreeStorage {
      -map~int,SensorRecord~ data_
    }

    class HashStorage {
      -unordered_map~int,SensorRecord~ data_
    }

    class HybridStorage {
      -map~int,unique_ptr~SensorRecord~~ orderedOwner_
      -unordered_map~int,SensorRecord*~ hashIndex_
      #onBeforeHashInsert(id) void
    }

    class InstrumentedStorage {
      -unique_ptr~IStorage~ inner_
      -StorageMetrics metrics_
      +metrics() StorageMetrics
      +resetMetrics() void
    }

    class StorageFactory {
      +create(kind) unique_ptr~IStorage~
    }

    class StorageEngine {
      -unique_ptr~IStorage~ storage_
      +addRecord(id, record) bool
      +updateRecord(id, record) bool
      +put/get/erase/contains/size/clear/range/keys/validate()
    }

    SensorRecord *-- SensorData : measurement
    IStorage <|.. TreeStorage
    IStorage <|.. HashStorage
    IStorage <|.. HybridStorage
    IStorage <|.. InstrumentedStorage
    InstrumentedStorage o--> IStorage : inner_
    StorageFactory ..> IStorage : crée (make_unique)
    StorageFactory ..> TreeStorage
    StorageFactory ..> HashStorage
    StorageFactory ..> HybridStorage
    StorageEngine o--> IStorage : possède
    StorageEngine ..> StorageFactory : utilise
    HybridStorage --> SensorRecord : possède via unique_ptr
    HybridStorage --> SensorRecord : observe via SensorRecord*
    TreeStorage --> SensorRecord : stocke par valeur
    HashStorage --> SensorRecord : stocke par valeur
```

## 2. Séquence — ajout d'un capteur (nominal)

```mermaid
sequenceDiagram
    participant App as Console (main)
    participant Engine as StorageEngine
    participant S as IStorage (stratégie)

    App->>Engine: addRecord(id, record)
    Engine->>S: contains(id)
    alt ID déjà utilisé
        S-->>Engine: true
        Engine-->>App: false (refus doublon)
    else ID libre
        S-->>Engine: false
        Engine->>S: put(id, record)
        S->>S: record.isValid() (SensorData)
        alt mesure invalide
            S-->>Engine: false
        else valide
            S->>S: normalise record.id = id, stocke
            S-->>Engine: true
        end
    end
```

## 3. Séquence — insertion HybridStorage avec rollback

```mermaid
sequenceDiagram
    participant H as HybridStorage
    participant Map as orderedOwner_ (map)
    participant Hash as hashIndex_ (unordered_map)

    H->>H: record.isValid() / make_unique<SensorRecord>
    H->>Map: emplace(id, unique_ptr)  (propriétaire)
    H->>Hash: onBeforeHashInsert + emplace(id, pointeur obs.)
    alt exception lors de l'insertion hash
        H->>Map: erase(insertedIt)  (rollback)
        H-->>H: exception propagée
        Note over Map,Hash: indexes cohérents, pas d'entrée partielle
    else succès
        H-->>H: true
    end
```

Le hook `onBeforeHashInsert()` permet d'injecter une exception dans les tests. Le rollback supprime l'entrée de l'index ordonné, détruisant l'objet possédé ; aucun pointeur observateur ne subsiste.

## 4. Séquence — suppression (HybridStorage)

```mermaid
sequenceDiagram
    participant H as HybridStorage
    participant Map as orderedOwner_
    participant Hash as hashIndex_

    H->>Map: find(id)
    alt clé absente
        H-->>H: false
    else clé présente
        H->>Hash: erase(id)   (retire l'observateur d'abord)
        H->>Map: erase(it)    (détruit le propriétaire)
        H-->>H: true
    end
```

L'index hash est vidé avant la destruction de l'objet possédé, afin qu'aucun pointeur observateur ne survive.

## 5. Séquence — modification (console)

```mermaid
sequenceDiagram
    participant App as Console
    participant Engine as StorageEngine
    participant S as IStorage

    App->>Engine: updateRecord(id, record)
    Engine->>S: contains(id)
    alt ID absent
        S-->>Engine: false
        Engine-->>App: false (refus)
    else ID présent
        S-->>Engine: true
        Engine->>S: put(id, record)  (id normalisé, conservé)
        S-->>Engine: true/false
        Engine-->>App: résultat
    end
```

## 6. Justification des patterns

- **Strategy** : contrat `IStorage` commun ; trois implémentations interchangeables testées par le même contrat.
- **Factory** : `StorageFactory::create` centralise la création (`make_unique`) et renvoie `unique_ptr<IStorage>` ; seul point dépendant des types concrets.
- **Facade** : `StorageEngine` expose une API simple, possède le stockage et ajoute la sémantique métier de supervision (`addRecord` refuse doublon, `updateRecord` refuse absent et conserve l'ID).
- **Decorator** : `InstrumentedStorage` ajoute compteurs/durée sans modifier les stratégies.

## 7. Compromis

- `HashStorage` trie les clés pour `keys()`/`range()` afin de respecter le contrat d'ordre croissant.
- `HybridStorage` duplique les index, pas les `SensorRecord` ; le coût est la maintenance des deux structures.
- La validation des mesures (`SensorData`) est conservée ; les champs texte ne sont pas validés au-delà de la saisie console non vide.
- Moteur non thread-safe ; RAM uniquement, pas de persistance.
