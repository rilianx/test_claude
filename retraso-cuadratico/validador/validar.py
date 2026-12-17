#!/usr/bin/env python3
"""Validador independiente: no comparte código con src/.

Lee una instancia y una o más soluciones, y para cada una:
  1. verifica que ROUTE sea una permutación de los clientes 1..n;
  2. calcula d(r, i) con Dijkstra desde el depósito sobre el grafo original
     y las distancias entre clientes consecutivos con Dijkstra desde cada uno;
  3. recalcula t_i, F_{alpha,p} y L = sum t_i y los compara con lo reportado.

Uso: python3 -I validador/validar.py INSTANCIA SOL [SOL ...]
Sale con código 1 si alguna solución falla.
"""
import heapq
import math
import sys

TOL = 1e-6  # tolerancia relativa


def leer_instancia(path):
    nombre, n, tipo, datos, en_datos = None, None, None, [], False
    with open(path) as f:
        for linea in f:
            linea = linea.split("#", 1)[0].strip()
            if not linea:
                continue
            if en_datos:
                datos.append([float(x) for x in linea.split()])
                continue
            clave, *resto = linea.split()
            if clave == "NAME":
                nombre = resto[0]
            elif clave == "CUSTOMERS":
                n = int(resto[0])
            elif clave == "TYPE":
                tipo = resto[0]
            elif clave == "DATA":
                en_datos = True
    N = n + 1
    if tipo == "EUC_2D":
        pts = datos[:N]
        arcos = [[math.dist(pts[u], pts[v]) for v in range(N)] for u in range(N)]
    elif tipo == "EXPLICIT":
        arcos = [[(None if x < 0 else x) for x in fila[:N]] for fila in datos[:N]]
    else:
        raise ValueError(f"TYPE desconocido: {tipo}")
    return nombre, n, arcos


def dijkstra(arcos, s):
    N = len(arcos)
    dist = [math.inf] * N
    dist[s] = 0.0
    pq = [(0.0, s)]
    while pq:
        d, u = heapq.heappop(pq)
        if d > dist[u]:
            continue
        for v, w in enumerate(arcos[u]):
            if w is None or v == u:
                continue
            if d + w < dist[v]:
                dist[v] = d + w
                heapq.heappush(pq, (dist[v], v))
    return dist


def leer_solucion(path):
    sol = {}
    with open(path) as f:
        for linea in f:
            partes = linea.split()
            if not partes:
                continue
            sol[partes[0]] = partes[1:]
    return {
        "alpha": float(sol["ALPHA"][0]),
        "p": math.inf if sol["P"][0] == "inf" else float(sol["P"][0]),
        "F": float(sol["F"][0]),
        "L": float(sol["L"][0]),
        "ruta": [int(x) for x in sol["ROUTE"]],
    }


def evaluar(arcos, ruta, alpha, p, cache):
    d0 = cache.setdefault(0, dijkstra(arcos, 0))
    t, previo, F, L = 0.0, 0, 0.0, 0.0
    for v in ruta:
        if previo not in cache:
            cache[previo] = dijkstra(arcos, previo)
        t += cache[previo][v]
        L += t
        exceso = max(0.0, t - alpha * d0[v])
        F = max(F, exceso) if math.isinf(p) else F + exceso ** p
        previo = v
    return F, L


def cerca(a, b):
    return abs(a - b) <= TOL * (1 + abs(b))


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    _, n, arcos = leer_instancia(argv[1])
    cache, fallas = {}, 0
    for path in argv[2:]:
        s = leer_solucion(path)
        errores = []
        if sorted(s["ruta"]) != list(range(1, n + 1)):
            errores.append("la ruta no es una permutación de 1..n")
        else:
            F, L = evaluar(arcos, s["ruta"], s["alpha"], s["p"], cache)
            if not cerca(F, s["F"]):
                errores.append(f"F reportado {s['F']:.10g} != recalculado {F:.10g}")
            if not cerca(L, s["L"]):
                errores.append(f"L reportado {s['L']:.10g} != recalculado {L:.10g}")
        if errores:
            fallas += 1
            print(f"FALLA {path}: " + "; ".join(errores))
        else:
            print(f"OK    {path}")
    return 1 if fallas else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
