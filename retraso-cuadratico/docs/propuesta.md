# Resumen de la propuesta

PDF completo: `docs/propuesta.pdf`.

**Problema.** Ruta desde un depósito r que minimiza
F_{α,p}(π) = Σ_i max{0, t_i − α d(r,i)}^p. Casos particulares:

- α = 1, p = 1: MLP (difiere en la constante Σ d(r,i)).
- α = 1, p = 2: retraso cuadrático (caso central); equivale al Traveling Firefighter
  Problem sobre la métrica de regret c^reg(u,v) = d(r,u) + c_uv − d(r,v) (Prop. 1).
- t_i ≤ α d(r,i) como restricción dura: factibilidad del multiplicative-RVRP.
- p → ∞: min-max del exceso.

**Brecha.** Nadie optimiza el retraso respecto del camino más corto con penalización
no lineal; los casos p > 1 solo tienen resultados de aproximación; no hay evaluación
eficiente de movimientos para costos cuadráticos; no hay cifras del precio de la equidad.

**Preguntas.**
- P1: ¿cuánto cambian las rutas con p ∈ {1, 1.5, 2, 3, ∞}, α ∈ [1, 2]? ¿Precio de la equidad?
- P2: ¿evaluación O(1) con α = 1 y O(log n) con α > 1?
- P3: ¿GILS-RVND adaptado alcanza óptimos en pequeñas y escala a 1000 clientes?
- P4: ¿k vehículos con capacidad?

**Plan (6 meses).** M1–M2 modelo exacto y validador; M2–M3 evaluación eficiente y
GILS-RVND; M3–M4 instancias, ajuste (irace) y experimentos; M4–M5 precio de la
equidad y k vehículos; M5–M6 redacción. Revistas: C&OR, EJOR, Transportation Science.

**Papers a conseguir en PDF** (para verificar afirmaciones y obtener resultados por
instancia): Silva et al. 2012 (GILS-RVND), Salehipour et al. 2011 (instancias TRP),
Farhadi et al. 2021 (TFP), Friggstad y Swamy 2014, Pfeiffer y Schulz 2022,
Vidal et al. 2015 (timing), Bektaş y Letchford 2020, y los marcados con † en la propuesta.
