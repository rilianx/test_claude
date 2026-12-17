#!/usr/bin/env python3
"""Reproduce el experimento preliminar (Sección 5, Tabla 2 de la propuesta).

Enumeración completa de las n! rutas (camino sin retorno) en cada instancia y
ruta óptima para cuatro objetivos, todos con desempate por sum t_i:
  TSP (largo), MLP (sum t_i), sum delta_i^2 (alpha=1, p=2), sum max{0, t_i - 1.2 d}^2.
Compara cada ruta con la del MLP en las instancias en que difiere.

Independiente de src/ (numpy puro). Uso:
  python3 -I scripts/preliminar.py instancias/preliminar/*.txt > resultados/preliminar.md
"""
import itertools
import math
import sys

import numpy as np


def leer(path):
    pts, en_datos = [], False
    with open(path) as f:
        for linea in f:
            linea = linea.split("#", 1)[0].strip()
            if not linea:
                continue
            if en_datos:
                pts.append([float(x) for x in linea.split()])
            elif linea.startswith("TYPE"):
                assert linea.split()[1] == "EUC_2D", "solo EUC_2D"
            elif linea == "DATA":
                en_datos = True
    return np.array(pts)


def lexmin(F, L):
    m = F.min()
    cand = np.flatnonzero(np.abs(F - m) <= 1e-9 * (1 + abs(m)))
    return cand[np.argmin(L[cand])]


def main(paths):
    pts0 = leer(paths[0])
    n = len(pts0) - 1
    perms = np.array(list(itertools.permutations(range(1, n + 1))))
    prev = np.hstack([np.zeros((len(perms), 1), dtype=int), perms[:, :-1]])
    objetivos = ["TSP (largo)", "sum delta^2", "sum max{0,t-1.2d}^2"]
    cambios = {o: [] for o in objetivos}
    n_alpha_cambia = 0
    for path in paths:
        P = leer(path)
        D = np.sqrt(((P[:, None, :] - P[None, :, :]) ** 2).sum(-1))
        t = np.cumsum(D[prev, perms], axis=1)
        d0 = D[0, perms]
        delta = t - d0
        L = t.sum(1)
        largo = t[:, -1]
        F = {
            "MLP": L,
            "TSP (largo)": largo,
            "sum delta^2": (delta ** 2).sum(1),
            "sum max{0,t-1.2d}^2": (np.maximum(0, t - 1.2 * d0) ** 2).sum(1),
        }
        opt = {k: lexmin(v, L) for k, v in F.items()}
        met = lambda r: np.array([L[r], delta[r].max(), (delta[r] ** 2).sum(), largo[r]])
        base = met(opt["MLP"])
        for o in objetivos:
            if not np.array_equal(perms[opt[o]], perms[opt["MLP"]]):
                cambios[o].append(100 * (met(opt[o]) - base) / base)
        if not np.array_equal(perms[opt["sum delta^2"]], perms[opt["sum max{0,t-1.2d}^2"]]):
            n_alpha_cambia += 1

    print(f"Experimento preliminar: {len(paths)} instancias, n = {n}, enumeración de {math.factorial(n)} rutas.\n")
    print("Variación % respecto de la ruta óptima del MLP, solo en instancias donde difiere: mediana [mín, máx].\n")
    print("| Objetivo | Rutas != MLP | sum t | max delta | sum delta^2 | Largo |")
    print("|---|---|---|---|---|---|")
    for o in objetivos:
        if not cambios[o]:
            print(f"| {o} | 0 | | | | |")
            continue
        A = np.array(cambios[o])
        celdas = [f"{np.median(A[:, k]):+.1f} [{A[:, k].min():+.1f}, {A[:, k].max():+.1f}]" for k in range(4)]
        print(f"| {o} | {len(A)} | " + " | ".join(celdas) + " |")
    print(f"\nalpha = 1.2 cambia la ruta óptima respecto de alpha = 1 (p = 2) en {n_alpha_cambia} de {len(paths)} instancias.")


if __name__ == "__main__":
    main(sys.argv[1:])
