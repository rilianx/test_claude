#!/usr/bin/env python3
"""Generador público de instancias euclidianas.

Clientes uniformes en [0, L]^2 y el depósito al centro (o en una esquina).

Uso: python3 -I scripts/generar.py --n 8 --cantidad 100 --semilla 2026 --dir instancias/preliminar
"""
import argparse
import os
import random


def generar(n, semilla, lado=100.0, deposito="centro"):
    rng = random.Random(semilla)
    dep = (lado / 2, lado / 2) if deposito == "centro" else (0.0, 0.0)
    return [dep] + [(rng.uniform(0, lado), rng.uniform(0, lado)) for _ in range(n)]


def escribir(path, nombre, pts):
    with open(path, "w") as f:
        f.write(f"NAME {nombre}\nCUSTOMERS {len(pts) - 1}\nTYPE EUC_2D\nDATA\n")
        for x, y in pts:
            f.write(f"{x:.6f} {y:.6f}\n")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--n", type=int, required=True)
    ap.add_argument("--cantidad", type=int, default=1)
    ap.add_argument("--semilla", type=int, default=2026)
    ap.add_argument("--deposito", choices=["centro", "esquina"], default="centro")
    ap.add_argument("--dir", required=True)
    a = ap.parse_args()
    os.makedirs(a.dir, exist_ok=True)
    for k in range(a.cantidad):
        nombre = f"euc_n{a.n}_{a.deposito}_s{a.semilla}_{k:03d}"
        escribir(os.path.join(a.dir, nombre + ".txt"), nombre, generar(a.n, a.semilla * 100000 + k, deposito=a.deposito))


if __name__ == "__main__":
    main()
