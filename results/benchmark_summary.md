# Résultats benchmarks (réels)

Sources : `results/benchmark_10k_100k_real.csv` et `results/benchmark_1m_real.csv` (générés par `sensor_benchmarks`, Release, 7 répétitions).
Machine : Linux Debian (Chromebook), exécution réelle locale.
1 000 000 exécuté avec 7 répétitions (environ 35 minutes, RSS final 135 Mo).

## Extraits (médiane ns)

| Opération | Stratégie | Taille | Variante | Médiane (ns) | Min | Max | Ecart-type |
|---|---|---:|---|---:|---:|---:|---:|
| insert | TreeStorage | 10000 | random | 5.19625e+06 | 3.01015e+06 | 8.8627e+06 | 1.7821e+06 |
| lookup_hit | TreeStorage | 10000 | random | 2.48255e+06 | 1.36455e+06 | 3.85325e+06 | 910076 |
| lookup_miss | TreeStorage | 10000 | random | 193174 | 190262 | 197050 | 2763.49 |
| erase | TreeStorage | 10000 | random | 2.18991e+06 | 1.91142e+06 | 5.40742e+06 | 1.42888e+06 |
| erase | TreeStorage | 10000 | sequential | 732662 | 694427 | 2.38899e+06 | 652328 |
| range | TreeStorage | 10000 | narrow | 199943 | 180330 | 265760 | 25833.3 |
| range | TreeStorage | 10000 | wide | 4.97993e+07 | 3.90982e+07 | 8.25277e+07 | 1.31559e+07 |
| insert | HashStorage | 10000 | random | 590304 | 571724 | 610144 | 13464 |
| lookup_hit | HashStorage | 10000 | random | 142857 | 104074 | 163728 | 19489.5 |
| lookup_miss | HashStorage | 10000 | random | 150905 | 109574 | 169465 | 17002.7 |
| erase | HashStorage | 10000 | random | 538821 | 460581 | 590762 | 37805.4 |
| erase | HashStorage | 10000 | sequential | 443423 | 374720 | 582201 | 72555.8 |
| range | HashStorage | 10000 | narrow | 1.66548e+07 | 1.6076e+07 | 5.15487e+07 | 1.22562e+07 |
| range | HashStorage | 10000 | wide | 1.1034e+08 | 1.08211e+08 | 1.20518e+08 | 3.74931e+06 |
| insert | HybridStorage | 10000 | random | 3.65688e+06 | 3.32316e+06 | 5.98376e+06 | 846804 |
| lookup_hit | HybridStorage | 10000 | random | 153361 | 138912 | 263117 | 50955.7 |
| lookup_miss | HybridStorage | 10000 | random | 154064 | 124387 | 220242 | 39664.2 |
| erase | HybridStorage | 10000 | random | 3.13833e+06 | 3.04591e+06 | 3.28466e+06 | 79195.5 |
| erase | HybridStorage | 10000 | sequential | 1.45772e+06 | 1.3746e+06 | 1.67452e+06 | 94564.4 |
| range | HybridStorage | 10000 | narrow | 207100 | 202675 | 250149 | 15601.8 |
| range | HybridStorage | 10000 | wide | 4.93779e+07 | 3.85801e+07 | 6.86863e+07 | 9.16872e+06 |
| insert | TreeStorage | 100000 | random | 5.90419e+07 | 5.24139e+07 | 1.37135e+08 | 2.79885e+07 |
| lookup_hit | TreeStorage | 100000 | random | 9.10076e+06 | 7.14209e+06 | 9.87208e+06 | 925473 |
| lookup_miss | TreeStorage | 100000 | random | 219455 | 215147 | 230147 | 4497.78 |
| erase | TreeStorage | 100000 | random | 8.82339e+07 | 8.03943e+07 | 1.03783e+08 | 6.75857e+06 |
| erase | TreeStorage | 100000 | sequential | 1.53455e+07 | 1.42256e+07 | 1.55345e+07 | 416172 |
| range | TreeStorage | 100000 | narrow | 4.92882e+06 | 4.70695e+06 | 7.27254e+06 | 827688 |
| range | TreeStorage | 100000 | wide | 3.64043e+09 | 3.37396e+09 | 3.96261e+09 | 2.06422e+08 |
| insert | HashStorage | 100000 | random | 1.82793e+07 | 1.60713e+07 | 1.34347e+08 | 3.99903e+07 |
| lookup_hit | HashStorage | 100000 | random | 733663 | 587323 | 793699 | 74841.9 |
| lookup_miss | HashStorage | 100000 | random | 67939 | 67472 | 68474 | 321.305 |
| erase | HashStorage | 100000 | random | 3.58068e+07 | 3.14415e+07 | 8.30034e+07 | 1.68961e+07 |
| erase | HashStorage | 100000 | sequential | 2.45489e+07 | 2.2412e+07 | 4.1843e+07 | 7.10286e+06 |
| range | HashStorage | 100000 | narrow | 7.05395e+08 | 6.34001e+08 | 8.08802e+08 | 5.88045e+07 |
| range | HashStorage | 100000 | wide | 2.30965e+09 | 2.10644e+09 | 2.57927e+09 | 1.59007e+08 |
| insert | HybridStorage | 100000 | random | 1.55529e+08 | 1.31154e+08 | 1.84729e+08 | 1.70779e+07 |
| lookup_hit | HybridStorage | 100000 | random | 1.26616e+06 | 1.20638e+06 | 2.21736e+06 | 332371 |
| lookup_miss | HybridStorage | 100000 | random | 68791 | 66296 | 69671 | 1054.62 |
| erase | HybridStorage | 100000 | random | 1.83495e+08 | 1.72662e+08 | 2.16543e+08 | 1.67751e+07 |
| erase | HybridStorage | 100000 | sequential | 5.00646e+07 | 4.34956e+07 | 6.23392e+07 | 6.14203e+06 |
| range | HybridStorage | 100000 | narrow | 7.35536e+06 | 6.49362e+06 | 5.30215e+07 | 1.5663e+07 |
| range | HybridStorage | 100000 | wide | 4.25478e+09 | 3.77819e+09 | 6.05342e+09 | 7.9229e+08 |

## 1 000 000 (extraits, médiane ns)

| Opération | Stratégie | Variante | Médiane (ns) | Min | Max | Ecart-type |
|---|---|---|---:|---:|---:|---:|
| insert | TreeStorage | random | 3.18103e+09 | 2.6997e+09 | 4.36286e+09 | 5.32847e+08 |
| insert | TreeStorage | ascending | 3.10367e+08 | 2.41612e+08 | 4.58628e+08 | 6.69638e+07 |
| insert | HashStorage | random | 5.96121e+08 | 5.33525e+08 | 7.16932e+08 | 6.82268e+07 |
| insert | HybridStorage | random | 4.4245e+09 | 4.07316e+09 | 4.7571e+09 | 2.49236e+08 |
| lookup_hit | TreeStorage | random | 5.976e+07 | 4.12101e+07 | 9.83507e+08 | 3.22552e+08 |
| lookup_hit | HashStorage | random | 2.92258e+06 | 2.89151e+06 | 5.17256e+06 | 779056 |
| lookup_hit | HybridStorage | random | 4.26524e+06 | 3.55296e+06 | 4.72588e+06 | 360517 |
| erase | TreeStorage | random | 7.7675e+09 | 4.82837e+09 | 1.26034e+10 | 2.61862e+09 |
| erase | HashStorage | random | 1.24358e+09 | 9.42129e+08 | 1.37143e+09 | 1.4953e+08 |
| erase | HybridStorage | random | 5.93819e+09 | 4.01112e+09 | 8.49977e+09 | 1.70481e+09 |
| range | TreeStorage | narrow | 5.95913e+08 | 5.42772e+08 | 8.45335e+08 | 1.1957e+08 |
| range | HashStorage | narrow | 2.07329e+10 | 1.6776e+10 | 2.41082e+10 | 2.13828e+09 |
| range | HybridStorage | narrow | 4.73169e+08 | 3.34504e+08 | 5.75352e+08 | 7.69862e+07 |
| range | TreeStorage | wide | 8.28539e+10 | 7.53209e+10 | 9.77362e+10 | 7.07415e+09 |
| range | HashStorage | wide | 4.40083e+10 | 3.94468e+10 | 4.70955e+10 | 2.48776e+09 |
| range | HybridStorage | wide | 6.03953e+10 | 5.87605e+10 | 8.04173e+10 | 7.02136e+09 |
| insert_decorator | TreeStorage | plain | 2.43369e+09 | 2.22834e+09 | 3.03808e+09 | 3.04478e+08 |
| insert_decorator | TreeStorage | decorated | 4.57185e+09 | 4.0866e+09 | 5.81648e+09 | 5.16052e+08 |
| insert_decorator | HashStorage | plain | 5.93561e+08 | 5.71184e+08 | 6.7752e+08 | 3.50381e+07 |
| insert_decorator | HashStorage | decorated | 7.31123e+08 | 6.81543e+08 | 9.681e+08 | 1.12938e+08 |
| insert_decorator | HybridStorage | plain | 3.38421e+09 | 2.96997e+09 | 4.62925e+09 | 5.35773e+08 |
| insert_decorator | HybridStorage | decorated | 4.71836e+09 | 4.4419e+09 | 5.4844e+09 | 3.36507e+08 |

## Mémoire 1 000 000 (PMR)

| Mesure | Taille | Allocations | Désallocations | Octets alloués | Octets courants | Delta RSS (kB) |
|---|---:|---:|---:|---:|---:|---:|
| pmr_map+new_delete | 1000000 | 1000000 | 1000000 | 64000000 | 0 | 0 |
| pmr_map+unsynchronized_pool | 1000000 | 1000000 | 1000000 | 64000000 | 0 | 0 |
| pmr_unordered_map+new_delete | 1000000 | 1000017 | 1000017 | 62813768 | 0 | 20516 |
| pmr_unordered_map+unsynchronized_pool | 1000000 | 1000017 | 1000017 | 62813768 | 0 | 6000 |

## Mémoire (PMR, mesures réelles 10k/100k)

| Mesure | Taille | Allocations | Désallocations | Octets alloués | Octets courants | Delta RSS (kB) |
|---|---:|---:|---:|---:|---:|---:|
| pmr_map+new_delete | 10000 | 10000 | 10000 | 640000 | 0 | 0 |
| pmr_map+unsynchronized_pool | 10000 | 10000 | 10000 | 640000 | 0 | 176 |
| pmr_unordered_map+new_delete | 10000 | 10010 | 10010 | 558816 | 0 | 0 |
| pmr_unordered_map+unsynchronized_pool | 10000 | 10010 | 10010 | 558816 | 0 | 236 |
| pmr_map+new_delete | 100000 | 100000 | 100000 | 6400000 | 0 | 0 |
| pmr_map+unsynchronized_pool | 100000 | 100000 | 100000 | 6400000 | 0 | 116 |
| pmr_unordered_map+new_delete | 100000 | 100014 | 100014 | 6726480 | 0 | 1352 |
| pmr_unordered_map+unsynchronized_pool | 100000 | 100014 | 100014 | 6726480 | 0 | 2972 |
