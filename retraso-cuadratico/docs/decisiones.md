# Decisiones

## Pendientes (las toma el investigador)

1. **Camino abierto o con retorno.** El código usa camino sin retorno (como el
   experimento preliminar). En el TRP de Salehipour et al. y en GILS-RVND de Silva
   et al. la latencia incluye el retorno al depósito (n+1 llegadas). Para comparar
   con los mejores valores conocidos del MLP (α = 1, p = 1) hace falta la variante
   con retorno. ¿Se agrega como opción `--retorno` o el problema es solo de camino?
2. **Distancias en instancias TRP.** ¿Euclidianas reales o redondeadas, como en el
   paper de Salehipour? Debe ser el criterio del paper con que se compara; hace falta
   su PDF para fijarlo.
3. **Modelo exacto.** No hay Gurobi en el contenedor. Opciones: (a) licencia académica
   de Gurobi para el MIQP; (b) HiGHS/SCIP con linealización por tramos; (c) por ahora
   el branch-and-bound propio (`--exact`), que resuelve n ≤ ~12. Recomiendo (c) para
   validar y (a) para el paper.
4. **Desempate lexicográfico.** Implementado: F y luego Σ t_i (Sección 8). ¿Se
   mantiene Σ t_i o se usa el largo?
5. **Resultado preliminar.** Con otra semilla, Σδ² reduce el mayor retraso en una
   mediana de 5,7 % (no 9,4 %) y en algunas instancias lo *aumenta* hasta +21,8 %
   (ver `bitacora.md`). ¿Se reformula la afirmación del resumen (por ejemplo,
   reportar Σδ² y la dispersión en vez de max δ) o se reporta max δ con su rango?

## Técnicas (resueltas; se informan)

- **Cierre de caminos más cortos.** La matriz se cierra con Floyd–Warshall al leer,
  así que t_i ≥ d(r,i) y la evaluación O(1) con α = 1 es exacta también en grafos
  no métricos.
- **Evaluación O(1).** Para cada subsecuencia se guardan T, W, C, S1 = Σe, S2 = Σe²
  con e = llegada local − α d(r,i), en una matriz O(n²) (adelante e invertida, como
  Silva et al.). Válida solo con α = 1 y p ∈ {1, 2}; si no, `--eval direct`.
- **O(log n) con α > 1 (diseño, sin implementar).** La propuesta dice que basta
  guardar los e_i ordenados con sumas prefijas por subsecuencia. Eso funciona para
  prefijos y sufijos (memoria O(n²) en total), pero swap y 2-opt concatenan un
  segmento intermedio de largo arbitrario, y guardar listas ordenadas para las O(n²)
  subsecuencias cuesta O(n³) de memoria (10⁹ para n = 1000). Alternativa que
  mantiene O(log n) por movimiento: recorrer los movimientos con i fijo y j
  creciente, insertando cada nodo nuevo del segmento en un árbol de Fenwick sobre
  claves fijas para ese i (para el segmento invertido de 2-opt la clave −R_k − αd_k
  es fija y el desfase R_j se aplica en la consulta). Costo O(n² log n) por
  exploración de vecindario, igual que la cota buscada, y memoria O(n).
  Conviene corregir la Sección 6 de la propuesta en este punto.

## Registro

- 2026-12-17: proyecto armado; GILS-RVND con los 5 vecindarios y parámetros de
  Silva et al. (I_max = 10, I_ILS = min(n,100), R ∈ {0, 0,01, …, 0,25}, double-bridge
  con segmentos en [1, ⌈n/10⌉]).
