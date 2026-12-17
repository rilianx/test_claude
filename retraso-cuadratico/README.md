# Ruteo con retraso cuadrático respecto del camino más corto

Código del proyecto descrito en `docs/propuesta.pdf` (resumen en
[`docs/propuesta.md`](docs/propuesta.md)). Problema: encontrar un orden π de los
clientes, partiendo del depósito r (camino sin retorno), que minimice

    F_{α,p}(π) = Σ_i max{0, t_i(π) − α·d(r,i)}^p ,   α ≥ 1, p ≥ 1 (o p = ∞)

con desempate lexicográfico por la latencia total L = Σ_i t_i.

## Estructura

| Ruta | Contenido |
|---|---|
| `src/` | C++17: lectura de instancias (con cierre de caminos más cortos), GILS-RVND adaptado, branch-and-bound exacto, autoprueba |
| `validador/validar.py` | Validador **independiente** (no comparte código con `src/`): Dijkstra, permutación, recálculo de F y L |
| `scripts/generar.py` | Generador público de instancias euclidianas |
| `scripts/preliminar.py` | Reproduce el experimento preliminar (Sección 5) por enumeración, en numpy |
| `scripts/test_exacto.py` | Prueba de extremo a extremo: enumeración vs. `--exact` vs. GILS-RVND, más validador |
| `instancias/preliminar/` | 100 instancias, n = 8, semilla 2026 |
| `resultados/` | Salidas de experimentos (una carpeta o archivo por campaña) |
| `docs/` | Propuesta, decisiones pendientes y bitácora |

## Compilar y probar

```bash
make
```

```bash
make test
```

`make test` corre `./retraso --selftest` (la evaluación O(1) contra la directa en
~620 000 movimientos) y `scripts/test_exacto.py` (24 combinaciones de instancia y
(α, p), incluidos α > 1, p = 1,5 y p = ∞).

## Uso

```bash
./retraso --inst instancias/preliminar/euc_n8_centro_s2026_000.txt --alpha 1 --p 2 --sol sol.txt
```

```bash
python3 -I validador/validar.py instancias/preliminar/euc_n8_centro_s2026_000.txt sol.txt
```

Opciones principales:

| Opción | Valor por defecto | Significado |
|---|---|---|
| `--alpha A` | 1 | tolerancia α ≥ 1 |
| `--p P` | 2 | exponente; `inf` = min-max |
| `--seed S` | 1 | semilla |
| `--imax K` | 10 | reinicios de GILS (Silva et al. 2012) |
| `--iils K` | min(n, 100) | iteraciones ILS sin mejora |
| `--time T` | sin límite | límite de tiempo en segundos |
| `--eval auto\|concat\|direct` | auto | `concat` = O(1) por movimiento (solo α = 1, p ∈ {1,2}); `direct` = O(n), cualquier (α, p) |
| `--neigh lista` | `swap,2opt,or1,or2,or3` | vecindarios del RVND (para la ablación) |
| `--exact` | — | branch-and-bound exacto (n ≲ 12) |
| `--sol ARCHIVO` | — | escribe la solución para el validador |
| `--verbose` | — | progreso y conteo de mejoras por vecindario |

La salida es una línea `clave=valor` (instancia, F, L, tiempo, tiempo al mejor, iteraciones).

## Formato de instancia

```
NAME nombre
CUSTOMERS n
TYPE EUC_2D            # o EXPLICIT
DATA
x0 y0                  # depósito
x1 y1
...
```

Con `EXPLICIT`, `DATA` trae n+1 filas de n+1 tiempos c_uv (asimétricos permitidos,
negativo = sin arco). El programa cierra la matriz con Floyd–Warshall, así que
t_i ≥ d(r,i) siempre; el validador usa Dijkstra por su cuenta.

## Estado

| Fase | Estado |
|---|---|
| 1. Modelo exacto y validador | B&B exacto y validador independiente listos y verificados. Falta el MIQP (no hay Gurobi en este contenedor; ver decisiones). |
| 2. Evaluación eficiente | O(1) para α = 1, p ∈ {1,2}: implementada y verificada (error ≤ 1,6·10⁻¹⁵). O(log n) para α > 1: diseñada (`docs/decisiones.md`), sin implementar; hoy α > 1 usa evaluación directa. |
| 3. Metaheurística y experimentos | GILS-RVND adaptado y funcionando; sin ajuste ni campañas. Faltan las instancias TRP de Salehipour et al. |
| 4. Precio de la equidad, k vehículos | No iniciada. |

Bitácora de resultados: [`docs/bitacora.md`](docs/bitacora.md).
