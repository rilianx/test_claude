// Objetivo F_{alpha,p}(pi) = sum_i max{0, t_i - alpha d(r,i)}^p, con desempate
// lexicográfico por la latencia total L = sum_i t_i (Sección 8 de la propuesta).
// p = infinito se representa con p <= 0 y significa F = max_i max{0, t_i - alpha d(r,i)}.
#pragma once
#include <cmath>
#include <vector>

#include "instance.hpp"

struct Params {
    double alpha = 1.0;
    double p = 2.0;            // <= 0 significa infinito
    bool pInf() const { return p <= 0; }
};

struct Cost {
    double F = 0;   // objetivo principal
    double L = 0;   // latencia total (desempate)
};

// Comparación lexicográfica con tolerancia relativa.
inline bool approxEq(double a, double b) {
    if (std::isinf(a) || std::isinf(b)) return a == b;
    return std::fabs(a - b) <= 1e-9 * (1.0 + std::fabs(b));
}
inline bool better(const Cost& a, const Cost& b) {
    if (!approxEq(a.F, b.F)) return a.F < b.F;
    return !approxEq(a.L, b.L) && a.L < b.L;
}

inline double penalty(double e, const Params& P) {
    if (e <= 0) return 0;
    if (P.p == 1.0) return e;
    if (P.p == 2.0) return e * e;
    return std::pow(e, P.p);
}

// Evaluación directa O(n). route contiene solo clientes (sin el depósito).
inline Cost evalDirect(const Instance& I, const std::vector<int>& route, const Params& P) {
    Cost r;
    double t = 0;
    int prev = 0;
    for (int v : route) {
        t += I.c[prev][v];
        r.L += t;
        const double e = t - P.alpha * I.d0[v];
        if (P.pInf()) { if (e > r.F) r.F = e; }
        else r.F += penalty(e, P);
        prev = v;
    }
    return r;
}
