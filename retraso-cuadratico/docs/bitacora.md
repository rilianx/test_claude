# Bitácora de resultados

## 2026-12-17 — Verificación inicial

- `./retraso --selftest`: 621 600 movimientos (5 vecindarios, n = 5..34, p ∈ {1,2},
  α = 1); error relativo máximo concat vs. directo 1,57·10⁻¹⁵.
- `scripts/test_exacto.py`: 4 instancias (n = 6, 7, 8, 8) × 6 combinaciones
  (α, p) ∈ {(1,1), (1,2), (1.2,2), (1.5,3), (1,∞), (1.3,1.5)}. `--exact` y GILS-RVND
  alcanzan el óptimo de la enumeración en Python en las 24; el validador acepta
  las 48 soluciones.

## 2026-12-17 — Experimento preliminar reproducido

`python3 -I scripts/preliminar.py instancias/preliminar/*.txt` (100 instancias,
n = 8, semilla 2026; desempate por Σ t_i en todos los objetivos). Salida completa:
`resultados/preliminar.md`.

| Objetivo | Rutas ≠ MLP | Σt | max δ | Σδ² | Largo |
|---|---|---|---|---|---|
| TSP (largo) | 57 | +9,9 [0, +56,1] | −10,7 [−35,1, +5,0] | +10,3 [−19,1, +125,8] | −6,7 |
| Σδ² | 27 | +1,5 [0, +8,6] | −5,7 [−31,7, +21,8] | −2,0 [−19,1, 0] | −3,5 |
| Σmax{0, t−1,2d}² | 31 | +1,5 [0, +10,0] | −5,7 [−31,7, +21,8] | −1,6 | −3,5 |

α = 1,2 cambia la ruta respecto de α = 1 en 4 de 100 instancias.

Comparado con la Tabla 2 de la propuesta (otra semilla): el sentido coincide
(Σδ² cambia la ruta en ~1 de cada 4, cuesta ~2 % de latencia y acorta la ruta),
pero la reducción mediana del mayor retraso es 5,7 % y no 9,4 %, y **max δ
puede empeorar** (+21,8 % en el peor caso): Σδ² no controla el máximo. Ver
decisión pendiente 5. Las cifras de la propuesta dependen de la semilla; conviene
reportarlas con varias semillas y tamaños.

## 2026-12-17 — Escala de GILS-RVND (una corrida, `--imax 1`, semilla 1)

Instancias euclidianas uniformes, depósito al centro, semilla 7. Todas las
soluciones pasan el validador.

| n | α | eval | F | tiempo (s) |
|---|---|---|---|---|
| 50 | 1 | concat | 3 708 818,1 | 0,04 |
| 50 | 1 | direct | 3 708 818,1 | 0,19 |
| 50 | 1,2 | direct | 3 766 029,1 | 0,33 |
| 100 | 1 | concat | 14 722 224,2 | 0,76 |
| 100 | 1 | direct | 14 722 224,2 | 5,2 |
| 100 | 1,2 | direct | 14 178 788,5 | 4,3 |
| 200 | 1 | concat | 59 496 680,9 | 6,0 |
| 200 | 1 | direct | 59 496 680,9 | 66,9 |
| 200 | 1,2 | direct | 58 348 836,2 | 41,0 |

Con la misma semilla, concat y direct siguen la misma trayectoria (mismo F), y
concat es 5–11× más rápido. Con α > 1 la evaluación directa O(n) no escala a
n = 1000: motiva implementar el O(log n).

**Señal a seguir:** en n = 50, la ruta hallada con α = 1,2 tiene F = 3 766 029,
pero la ruta hallada con α = 1 tiene F_{1,2} ≤ F_1 = 3 708 818. O sea, la búsqueda
con α > 1 queda peor que una solución que ya conocemos: parece el riesgo de
"mesetas" de la Sección 8 (muchos clientes con costo nulo, el paisaje se aplana).
Las soluciones son válidas (pasan el validador); es un problema de búsqueda, no de
evaluación. Ideas a probar: iniciar desde la solución de α = 1, o usar F_1 como
guía secundaria.

Siguiente para escalar a 1000: la reconstrucción completa de la matriz de
subsecuencias tras cada mejora es O(n²); Silva et al. actualizan solo el rango
afectado. Medir con un perfil antes de optimizar.
