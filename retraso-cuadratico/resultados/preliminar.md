Experimento preliminar: 100 instancias, n = 8, enumeración de 40320 rutas.

Variación % respecto de la ruta óptima del MLP, solo en instancias donde difiere: mediana [mín, máx].

| Objetivo | Rutas != MLP | sum t | max delta | sum delta^2 | Largo |
|---|---|---|---|---|---|
| TSP (largo) | 57 | +9.9 [+0.0, +56.1] | -10.7 [-35.1, +5.0] | +10.3 [-19.1, +125.8] | -6.7 [-19.7, -0.0] |
| sum delta^2 | 27 | +1.5 [+0.0, +8.6] | -5.7 [-31.7, +21.8] | -2.0 [-19.1, -0.0] | -3.5 [-18.2, +8.6] |
| sum max{0,t-1.2d}^2 | 31 | +1.5 [+0.0, +10.0] | -5.7 [-31.7, +21.8] | -1.6 [-19.1, +3.5] | -3.5 [-18.2, +8.6] |

alpha = 1.2 cambia la ruta óptima respecto de alpha = 1 (p = 2) en 4 de 100 instancias.
