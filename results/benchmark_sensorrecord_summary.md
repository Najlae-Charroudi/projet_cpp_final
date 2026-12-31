# Synthèse benchmark — modèle SensorRecord (réel)

Source : `results/benchmark_10k_100k_sensorrecord.csv` (généré par `sensor_benchmarks`, build Release, 7 répétitions).
Tailles : 10000, 100000. Modèle mesuré : `SensorRecord` (contenant `SensorData`). Résultats réels dépendants de la machine ; aucune valeur inventée.

## Extraits (médiane ns, min/max)

| Opération | Stratégie | Taille | Variante | Médiane (ns) | Min | Max |
|---|---|---:|---|---:|---:|---:|
| insert | TreeStorage | 10000 | random | 1.36377e+07 | 7.47011e+06 | 2.62728e+07 |
| lookup_hit | TreeStorage | 10000 | random | 1.08853e+07 | 2.54266e+06 | 8.19557e+07 |
| lookup_miss | TreeStorage | 10000 | random | 266181 | 249632 | 1.05557e+07 |
| erase | TreeStorage | 10000 | random | 1.27293e+07 | 4.33682e+06 | 1.89549e+07 |
| range | TreeStorage | 10000 | narrow | 234105 | 225060 | 1.08523e+06 |
| range | TreeStorage | 10000 | wide | 1.57689e+08 | 1.02531e+08 | 2.85378e+08 |
| insert | HashStorage | 10000 | random | 2.43046e+06 | 2.40844e+06 | 6.19762e+06 |
| lookup_hit | HashStorage | 10000 | random | 1.30288e+06 | 993766 | 5.36065e+06 |
| lookup_miss | HashStorage | 10000 | random | 405923 | 327801 | 503738 |
| erase | HashStorage | 10000 | random | 1.9406e+06 | 1.19624e+06 | 4.23821e+06 |
| range | HashStorage | 10000 | narrow | 3.8278e+07 | 3.40916e+07 | 4.73469e+07 |
| range | HashStorage | 10000 | wide | 2.35708e+08 | 1.7895e+08 | 5.83577e+08 |
| insert | HybridStorage | 10000 | random | 1.19481e+07 | 6.29326e+06 | 4.26759e+07 |
| lookup_hit | HybridStorage | 10000 | random | 1.86533e+06 | 966107 | 1.35166e+07 |
| lookup_miss | HybridStorage | 10000 | random | 409915 | 257632 | 486972 |
| erase | HybridStorage | 10000 | random | 5.18126e+06 | 3.5594e+06 | 1.26075e+07 |
| range | HybridStorage | 10000 | narrow | 245878 | 237219 | 299076 |
| range | HybridStorage | 10000 | wide | 1.35842e+08 | 9.49896e+07 | 1.52282e+08 |
| insert | TreeStorage | 100000 | random | 1.35412e+08 | 1.2866e+08 | 2.89005e+08 |
| lookup_hit | TreeStorage | 100000 | random | 1.57511e+07 | 1.30112e+07 | 3.02528e+07 |
| lookup_miss | TreeStorage | 100000 | random | 303908 | 287745 | 319351 |
| erase | TreeStorage | 100000 | random | 1.98045e+08 | 1.63643e+08 | 2.47832e+08 |
| range | TreeStorage | 100000 | narrow | 8.1131e+06 | 7.40729e+06 | 9.70592e+06 |
| range | TreeStorage | 100000 | wide | 5.67746e+09 | 5.40708e+09 | 6.94484e+09 |
| insert | HashStorage | 100000 | random | 6.29266e+07 | 5.02143e+07 | 1.05497e+08 |
| lookup_hit | HashStorage | 100000 | random | 6.5894e+06 | 4.49983e+06 | 1.58536e+08 |
| lookup_miss | HashStorage | 100000 | random | 70580 | 67562 | 2.02737e+06 |
| erase | HashStorage | 100000 | random | 1.64547e+08 | 1.21882e+08 | 4.80139e+08 |
| range | HashStorage | 100000 | narrow | 2.00237e+09 | 1.79236e+09 | 2.23656e+09 |
| range | HashStorage | 100000 | wide | 4.25404e+09 | 3.74926e+09 | 4.71986e+09 |
| insert | HybridStorage | 100000 | random | 2.60163e+08 | 2.00735e+08 | 3.61817e+08 |
| lookup_hit | HybridStorage | 100000 | random | 6.82422e+06 | 5.853e+06 | 1.35077e+07 |
| lookup_miss | HybridStorage | 100000 | random | 67207 | 61961 | 2.09005e+06 |
| erase | HybridStorage | 100000 | random | 2.71275e+08 | 2.09014e+08 | 3.42467e+08 |
| range | HybridStorage | 100000 | narrow | 1.27502e+07 | 8.91529e+06 | 1.49858e+07 |
| range | HybridStorage | 100000 | wide | 6.14619e+09 | 5.78416e+09 | 6.62367e+09 |

## Mémoire (PMR, mesures réelles)

| Mesure | Taille | Allocations | Désallocations | Octets alloués | Octets courants | Delta RSS (kB) |
|---|---:|---:|---:|---:|---:|---:|
| pmr_map+new_delete | 10000 | 10000 | 10000 | 640000 | 0 | 0 |
| pmr_map+unsynchronized_pool | 10000 | 10000 | 10000 | 640000 | 0 | 152 |
| pmr_unordered_map+new_delete | 10000 | 10010 | 10010 | 558816 | 0 | -164 |
| pmr_unordered_map+unsynchronized_pool | 10000 | 10010 | 10010 | 558816 | 0 | 236 |
| pmr_map+new_delete | 100000 | 100000 | 100000 | 6400000 | 0 | 0 |
| pmr_map+unsynchronized_pool | 100000 | 100000 | 100000 | 6400000 | 0 | 0 |
| pmr_unordered_map+new_delete | 100000 | 100014 | 100014 | 6726480 | 0 | 0 |
| pmr_unordered_map+unsynchronized_pool | 100000 | 100014 | 100014 | 6726480 | 0 | 0 |

## Lecture rapide

- `HashStorage` offre les meilleures recherches/insertion aléatoire moyennes (O(1) amorti), mais paie un coût sur `range`/`keys` (tri).
- `TreeStorage` garde des `range`/`keys` ordonnés naturellement.
- `HybridStorage` combine index hash (recherche) et map ordonnée (parcours), avec surcoût mémoire/maintenance des deux index.
