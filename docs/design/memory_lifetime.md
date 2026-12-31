# Gestion mémoire, durée de vie et stabilité

## Règles générales

- Aucune utilisation de `new`/`delete` dans la logique métier.
- RAII partout : conteneurs STL, `std::unique_ptr`, `std::make_unique`.
- Propriété explicite : `StorageFactory` retourne `std::unique_ptr<IStorage>` ; `StorageEngine` possède le stockage via `std::unique_ptr<IStorage>`.
- `IStorage` déclare un destructeur virtuel.

## Propriété des données

- `TreeStorage` / `HashStorage` : stockent `SensorRecord` **par valeur** dans le conteneur (`std::map` / `std::unordered_map`). Le conteneur possède les valeurs.
- `HybridStorage` :
  - `std::map<int, std::unique_ptr<SensorRecord>> orderedOwner_` est le **propriétaire unique** des enregistrements.
  - `std::unordered_map<int, SensorRecord*> hashIndex_` contient des **pointeurs observateurs non propriétaires** vers les mêmes objets.
  - Les deux index référencent le **même** `SensorRecord` (pas de duplication d'objet).

## Stabilité des adresses

- `TreeStorage` (`std::map`) : les nœuds restent stables sauf l'élément effacé.
- `HashStorage` (`std::unordered_map`) : un rehash peut invalider itérateurs/pointeurs ; le code ne conserve pas d'itérateurs entre opérations.
- `HybridStorage` : l'adresse d'un `SensorRecord` est stable car l'objet est détenu par `unique_ptr` dans la map propriétaire. Une mise à jour remplace le contenu (`*owned = record`) sans changer l'adresse ; le pointeur observateur du hash reste valide tant que l'élément n'est pas effacé. Un rehash de l'`unordered_map` réorganise la table mais ne modifie pas les valeurs des pointeurs stockés ni les objets possédés.

## Effets des opérations

### `put(id, record)`
- Valide la mesure (`SensorRecord::isValid()` → `SensorData::isValid()`), normalise `record.id = id`.
- `TreeStorage`/`HashStorage` : insertion/remplacement par valeur dans le conteneur.
- `HybridStorage` : mise à jour en place si la clé existe (adresse conservée) ; sinon création par `std::make_unique<SensorRecord>`, insertion dans la map propriétaire puis dans l'index hash.

### `erase(id)`
- `TreeStorage`/`HashStorage` : supprime l'entrée du conteneur. Les références/itérateurs vers l'élément effacé sont invalidés (comportement STL standard) ; les autres éléments de `std::map` restent valides.
- `HybridStorage` : supprime d'abord l'entrée du hash (observateur), puis l'entrée de la map propriétaire (ce qui détruit l'objet). Après suppression, l'ancien pointeur observateur ne doit plus être utilisé.

### `clear()`
- `TreeStorage`/`HashStorage` : détruit toutes les entrées.
- `HybridStorage` : vide `hashIndex_` d'abord (observateurs), puis `orderedOwner_` (destruction des objets possédés). Après `clear()`, plus aucun `SensorRecord` n'existe.

### `range()` / `keys()`
- Lecture seule ; ne modifient pas la structure. `HashStorage` construit un vecteur de clés puis le trie (ordre croissant garanti).

### Destruction du moteur
- `TreeStorage`/`HashStorage` : destruction automatique des membres (RAII).
- `HybridStorage` : destruction automatique des membres (ordre inverse de déclaration en C++) ; les pointeurs observateurs deviennent invalides quand les `unique_ptr` détruisent les objets.
- `StorageEngine` : détruit son `unique_ptr<IStorage>` (destructeur virtuel).

## Copie / déplacement

- `IStorage` interdit copie et déplacement (`= delete`) pour éviter la copie polymorphe et les ambiguïtés de propriété.
- `TreeStorage`/`HashStorage`/`HybridStorage` héritent de cette contrainte.
- `InstrumentedStorage` possède `inner_` par `std::unique_ptr` (non copiable).
- `StorageEngine` est déplaçable via son membre `unique_ptr` (non copiable).

## Garantie forte / rollback (HybridStorage)

- Nouvelle insertion : `make_unique<SensorRecord>` puis insertion dans `orderedOwner_` puis insertion dans `hashIndex_`.
- Si l'insertion dans l'index hash échoue (exception, simulée par hook de test `onBeforeHashInsert`), le rollback supprime l'entrée insérée dans `orderedOwner_`.
- Résultat : les deux index restent cohérents (même ensemble de clés, pas d'entrée partielle, pas de fuite). Garantie forte pour cette opération.
- La mise à jour d'une clé existante modifie le contenu en place (pas de changement structurel des index).

## Validation de cohérence

- `TreeStorage::validate()` / `HashStorage::validate()` : vérifient IDs cohérents, mesures valides, unicité/ordre des clés.
- `HybridStorage::validate()` : vérifie égalité des tailles, présence réciproque des clés, pointeurs non nuls, correspondance des adresses (`hashIndex_` pointe vers l'objet possédé par `orderedOwner_`) et validité des enregistrements.

## Limites

- Stockage RAM uniquement ; pas de persistance.
- Moteur non thread-safe (la concurrence est hors périmètre, traitée seulement comme audit de prévention C8).
- `std::unordered_map` peut rehasher : aucun pointeur/itérateur n'est conservé au-delà d'une opération.
