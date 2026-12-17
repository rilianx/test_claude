#!/usr/bin/env python3
"""Prueba de extremo a extremo en instancias pequeñas.

Para varias instancias (n = 6..8) y varios (alpha, p):
  - óptimo por enumeración en Python (independiente del C++);
  - ./retraso --exact debe dar el mismo F (y L);
  - ./retraso (GILS-RVND) debe alcanzarlo;
  - todas las soluciones pasan por el validador independiente.
Se ejecuta desde la raíz del proyecto (make test).
"""
import itertools
import math
import os
import subprocess
import sys
import tempfile

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(RAIZ, "scripts"))
from generar import escribir, generar  # noqa: E402

CASOS = [(1.0, "1"), (1.0, "2"), (1.2, "2"), (1.5, "3"), (1.0, "inf"), (1.3, "1.5")]


def enumerar(pts, alpha, p):
    n = len(pts) - 1
    D = [[math.dist(a, b) for b in pts] for a in pts]
    mejor = (math.inf, math.inf)
    for perm in itertools.permutations(range(1, n + 1)):
        t, prev, F, L = 0.0, 0, 0.0, 0.0
        for v in perm:
            t += D[prev][v]
            L += t
            e = max(0.0, t - alpha * D[0][v])
            F = max(F, e) if p == "inf" else F + e ** float(p)
            prev = v
        if F < mejor[0] - 1e-9 * (1 + abs(mejor[0])) or (
            abs(F - mejor[0]) <= 1e-9 * (1 + abs(mejor[0])) and L < mejor[1]
        ):
            mejor = (F, L)
    return mejor


def correr(args):
    out = subprocess.run([os.path.join(RAIZ, "retraso")] + args, capture_output=True, text=True, check=True).stdout
    return {k: v for k, v in (x.split("=", 1) for x in out.split())}


def main():
    fallas = 0
    with tempfile.TemporaryDirectory() as tmp:
        for k, n in enumerate([6, 7, 8, 8]):
            inst = os.path.join(tmp, f"t{k}.txt")
            pts = generar(n, 777 + k)
            escribir(inst, f"t{k}", pts)
            # Las coordenadas se redondean al escribir: releerlas igual que el C++.
            with open(inst) as f:
                pts = [tuple(map(float, l.split())) for l in f.read().split("DATA\n")[1].strip().splitlines()]
            for alpha, p in CASOS:
                F, L = enumerar(pts, alpha, p)
                sols = []
                for modo in (["--exact"], ["--seed", "1", "--imax", "3"]):
                    sol = os.path.join(tmp, f"t{k}_{alpha}_{p}_{modo[0]}.sol")
                    r = correr(["--inst", inst, "--alpha", str(alpha), "--p", p, "--sol", sol] + modo)
                    sols.append(sol)
                    ok = abs(float(r["F"]) - F) <= 1e-6 * (1 + F) and abs(float(r["L"]) - L) <= 1e-6 * (1 + L)
                    estado = "OK   " if ok else "FALLA"
                    fallas += not ok
                    print(f"{estado} n={n} alpha={alpha} p={p} {r['mode']:5s} F={float(r['F']):.6f} (enum {F:.6f})")
                v = subprocess.run(
                    [sys.executable, "-I", os.path.join(RAIZ, "validador", "validar.py"), inst] + sols,
                    capture_output=True, text=True,
                )
                if v.returncode != 0:
                    fallas += 1
                    print(v.stdout)
    print("test_exacto:", "OK" if fallas == 0 else f"{fallas} FALLAS")
    return 1 if fallas else 0


if __name__ == "__main__":
    sys.exit(main())
