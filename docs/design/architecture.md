# Architecture de la plateforme de supervision de capteurs

## Vue d'ensemble

La plateforme stocke des `SensorRecord` en mémoire RAM, identifiés par un `id` entier unique. L'API commune est définie par `IStorage` (Strategy) ; la création des stratégies est centralisée dans `StorageFactory` ; `StorageEngine` fournit une API simple (Facade) ; `InstrumentedStorage` ajoute une instrumentation optionnelle (Decorator).

## Modèle de données

```text
SensorRecord
  - id: int
  - name: std::string
  - location: std::string
  - type: std::string
  - measurement: SensorData
  - active: bool
  + isValid() : bool  (délègue à measurement.isValid())

SensorData (mesure)
  - speed: double     [0, 400] km/h
  - flow: double      [0, 10000] m3/h
  - occupancy: double [0, 100] %
  + isValid() : bool  (valeurs finies + plages)
```

`SensorRecord::isValid()` délègue à `SensorData::isValid()`. Les plages de `SensorData` sont conservées telles quelles.

## Diagramme de classes (résumé)

```text
                           <<interface>>
                            IStorage
  + put(id, record): bool
  + get(id): optional<SensorRecord>
  + erase(id): bool
  + contains(id): bool
  + size(): size_t
  + clear(): void
  + range(low,high): vector<int>
  + keys(): vector<int>
  + validate(): bool
            ^            ^               ^
            |            |               |
     TreeStorage    HashStorage    HybridStorage
     - map<int,     - unordered    - map<int, unique_ptr<SensorRecord>> (owner)
       SensorRecord>  _map<int,      - unordered_map<int, SensorRecord*> (index, non-owner)
                      SensorRecord>

IStorage <|.. InstrumentedStorage (Decorator)
InstrumentedStorage o--> IStorage : unique_ptr<IStorage> inner_

StorageFactory ..> TreeStorage/HashStorage/HybridStorage : make_unique
StorageFactory --> IStorage : unique_ptr<IStorage>

StorageEngine o--> IStorage : unique_ptr<IStorage> (Facade)
StorageEngine ..> StorageFactory
```

## Diagramme de séquence (insertion via la console)

```text
main -> StorageEngine : addRecord(id, record)      (choix stratégie au démarrage via Factory)
StorageEngine -> IStorage : contains(id)            (refuse si ID déjà utilisé)
StorageEngine -> IStorage : put(id, record)
IStorage(Tree/Hash/Hybrid) -> record : isValid()    (délègue à SensorData::isValid())
alt invalide
  Storage --> StorageEngine : false
else valide
  Storage : normalise record.id = id, stocke l'enregistrement
  Storage --> StorageEngine : true
end
```

## Justification des patterns

- **Strategy** : `IStorage` définit le contrat commun ; `TreeStorage`, `HashStorage`, `HybridStorage` sont interchangeables (même contrat, testées par les mêmes tests de contrat).
- **Factory** : `StorageFactory::create(StorageKind)` est le seul endroit qui instancie une stratégie concrète ; elle retourne `std::unique_ptr<IStorage>` (propriété explicite, `std::make_unique`).
- **Facade** : `StorageEngine` masque la création/possession du stockage et expose une API simple. Il offre `addRecord` (refuse doublon) et `updateRecord` (refuse ID absent, préserve l'ID), utilisés par la console.
- **Decorator** : `InstrumentedStorage` enveloppe un `IStorage` et mesure compteurs/durée sur `put/get/erase/range/keys` sans modifier la logique métier.

## Compromis par stratégie

- `TreeStorage` (`std::map`) : ordre naturel, `range`/`keys` en O(log n + k), insertion/recherche O(log n).
- `HashStorage` (`unordered_map`) : recherche moyenne O(1) ; `keys()`/`range()` trient les clés pour respecter le contrat d'ordre croissant (coût O(n log n) lors de ces appels).
- `HybridStorage` : combine map ordonnée (propriétaire) et index hash (non propriétaire) pour recherche rapide + parcours ordonné. Surcoût : deux index à maintenir, sans duplication des `SensorRecord`.

## Propriété et durée de vie (résumé)

- `TreeStorage`/`HashStorage` : stockent des `SensorRecord` par valeur (RAII, conteneurs propriétaires).
- `HybridStorage` : `std::unique_ptr<SensorRecord>` dans la map ordonnée = **propriétaire unique** ; `unordered_map` ne stocke que des pointeurs observateurs non propriétaires vers ces mêmes objets. En cas d'échec d'insertion dans l'index hash, un rollback retire l'entrée de la map propriétaire.
- `StorageEngine`/Factory : propriété transmise par `std::unique_ptr`. Pas de `new`/`delete` manuel dans la logique métier.

## Limites

- Stockage RAM uniquement ; données perdues à la fermeture.
- Pas de persistance, pas de base de données, pas de réseau/web, pas de communication matérielle.
- Moteur non thread-safe.
- `put()` renvoie `bool` (mesures invalides refusées). Les identifiants négatifs sont acceptés par le conteneur sous-jacent.
