// GILS-RVND adaptado a F_{alpha,p} (retraso respecto del camino más corto).
//
// Modos:
//   ./retraso --inst X [opciones]          metaheurística GILS-RVND
//   ./retraso --inst X --exact             branch-and-bound exacto (n pequeño)
//   ./retraso --selftest                   verifica concat vs. evaluación directa
//
// Ver README.md para las opciones.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "instance.hpp"
#include "localsearch.hpp"
#include "objective.hpp"

using Clock = std::chrono::steady_clock;
static double secondsSince(Clock::time_point t0) {
    return std::chrono::duration<double>(Clock::now() - t0).count();
}

struct Options {
    std::string inst, solOut;
    Params P;
    unsigned long long seed = 1;
    int imax = 10;            // reinicios (Silva et al.: 10)
    int iils = -1;            // iteraciones ILS sin mejora (Silva: min(n,100))
    double timeLimit = 0;     // segundos; 0 = sin límite
    std::string eval = "auto";
    std::string neigh = "swap,2opt,or1,or2,or3";
    bool exact = false, selftest = false, verbose = false;
};

static void usage() {
    std::puts(
        "uso: retraso --inst ARCHIVO [--alpha A] [--p P|inf] [--seed S] [--imax K]\n"
        "             [--iils K] [--time T] [--eval auto|concat|direct]\n"
        "             [--neigh swap,2opt,or1,or2,or3] [--sol SALIDA] [--exact] [--verbose]\n"
        "       retraso --selftest");
}

static Options parse(int argc, char** argv) {
    Options o;
    for (int k = 1; k < argc; ++k) {
        std::string a = argv[k];
        auto next = [&]() -> std::string {
            if (k + 1 >= argc) throw std::runtime_error("falta valor para " + a);
            return argv[++k];
        };
        if (a == "--inst") o.inst = next();
        else if (a == "--alpha") o.P.alpha = std::stod(next());
        else if (a == "--p") { std::string v = next(); o.P.p = (v == "inf") ? 0 : std::stod(v); }
        else if (a == "--seed") o.seed = std::stoull(next());
        else if (a == "--imax") o.imax = std::stoi(next());
        else if (a == "--iils") o.iils = std::stoi(next());
        else if (a == "--time") o.timeLimit = std::stod(next());
        else if (a == "--eval") o.eval = next();
        else if (a == "--neigh") o.neigh = next();
        else if (a == "--sol") o.solOut = next();
        else if (a == "--exact") o.exact = true;
        else if (a == "--selftest") o.selftest = true;
        else if (a == "--verbose") o.verbose = true;
        else if (a == "-h" || a == "--help") { usage(); std::exit(0); }
        else throw std::runtime_error("opción desconocida: " + a);
    }
    if (o.P.alpha < 1) throw std::runtime_error("alpha debe ser >= 1");
    if (!o.P.pInf() && o.P.p < 1) throw std::runtime_error("p debe ser >= 1 o inf");
    return o;
}

static std::vector<NType> parseNeigh(const std::string& s) {
    std::vector<NType> r;
    std::stringstream ss(s);
    std::string tok;
    while (std::getline(ss, tok, ',')) {
        bool ok = false;
        for (int t = 0; t < NUM_NEIGH; ++t)
            if (tok == neighName((NType)t)) { r.push_back((NType)t); ok = true; }
        if (!ok) throw std::runtime_error("vecindario desconocido: " + tok);
    }
    return r;
}

// ---------------------------------------------------------------- GILS-RVND
struct Stats {
    long long tried[NUM_NEIGH] = {}, improved[NUM_NEIGH] = {};
    long long lsCalls = 0, iterations = 0;
};

class GilsRvnd {
public:
    GilsRvnd(const Instance& I, const Options& o, Evaluator& ev)
        : I_(I), o_(o), ev_(ev), rng_(o.seed), neigh_(parseNeigh(o.neigh)) {}

    std::vector<int> run(Cost& bestCost, double& tBest, Stats& st) {
        const auto t0 = Clock::now();
        const int n = I_.n;
        const int iils = o_.iils > 0 ? o_.iils : std::min(n, 100);
        std::vector<int> best;
        bestCost = Cost{INFINITY, INFINITY};
        for (int it = 0; it < o_.imax; ++it) {
            std::vector<int> s = construct();
            Cost cs = ev_.costOf(s);
            std::vector<int> sBest = s;
            Cost cBest = cs;
            int iter = 0;
            while (iter < iils) {
                rvnd(s, cs, st);
                ++st.iterations;
                if (better(cs, cBest)) {
                    sBest = s; cBest = cs; iter = 0;
                    if (better(cBest, bestCost)) { best = sBest; bestCost = cBest; tBest = secondsSince(t0); }
                }
                if (o_.timeLimit > 0 && secondsSince(t0) > o_.timeLimit) break;
                s = perturb(sBest);
                cs = ev_.costOf(s);
                ++iter;
            }
            if (better(cBest, bestCost)) { best = sBest; bestCost = cBest; tBest = secondsSince(t0); }
            if (o_.verbose)
                std::fprintf(stderr, "reinicio %d: F=%.6f L=%.6f mejor F=%.6f (%.2fs)\n", it, cBest.F, cBest.L,
                             bestCost.F, secondsSince(t0));
            if (o_.timeLimit > 0 && secondsSince(t0) > o_.timeLimit) break;
        }
        return best;
    }

private:
    const Instance& I_;
    const Options& o_;
    Evaluator& ev_;
    std::mt19937_64 rng_;
    std::vector<NType> neigh_;

    int randInt(int a, int b) { return std::uniform_int_distribution<int>(a, b)(rng_); }

    // Construcción aleatorizada de Silva et al.: lista restringida con los
    // clientes más cercanos al último insertado, de tamaño floor(R*|CL|), R en {0,...,0.25}.
    std::vector<int> construct() {
        const double R = randInt(0, 25) / 100.0;
        std::vector<int> s{0}, cl;
        for (int v = 1; v <= I_.n; ++v) cl.push_back(v);
        while (!cl.empty()) {
            const int last = s.back();
            std::sort(cl.begin(), cl.end(), [&](int a, int b) { return I_.c[last][a] < I_.c[last][b]; });
            const int rcl = std::max(1, (int)std::floor(R * cl.size()));
            const int k = randInt(0, rcl - 1);
            s.push_back(cl[k]);
            cl.erase(cl.begin() + k);
        }
        return s;
    }

    void rvnd(std::vector<int>& s, Cost& cs, Stats& st) {
        ++st.lsCalls;
        ev_.load(s);
        std::vector<NType> nl = neigh_;
        while (!nl.empty()) {
            const int k = randInt(0, (int)nl.size() - 1);
            const NType t = nl[k];
            Move m{};
            Cost cm;
            ++st.tried[(int)t];
            if (ev_.bestMove(s, t, cs, m, cm)) {
                s = applyMove(s, m);
                cs = cm;
                ++st.improved[(int)t];
                ev_.load(s);
                nl = neigh_;
            } else {
                nl.erase(nl.begin() + k);
            }
        }
    }

    // Double-bridge de Silva et al.: intercambia dos segmentos disjuntos de
    // largo aleatorio en [1, ceil(n/10)].
    std::vector<int> perturb(const std::vector<int>& s) {
        const int n = (int)s.size() - 1;
        if (n < 2) return s;
        const int maxL = std::max(1, (int)std::ceil(n / 10.0));
        for (int tries = 0; tries < 1000; ++tries) {
            const int l1 = randInt(1, maxL), l2 = randInt(1, maxL);
            if (l1 + l2 > n) continue;
            const int p1 = randInt(1, n - l1 - l2 + 1);
            const int p2 = randInt(p1 + l1, n - l2 + 1);
            std::vector<int> t(s.begin(), s.begin() + p1);
            t.insert(t.end(), s.begin() + p2, s.begin() + p2 + l2);
            t.insert(t.end(), s.begin() + p1 + l1, s.begin() + p2);
            t.insert(t.end(), s.begin() + p1, s.begin() + p1 + l1);
            t.insert(t.end(), s.begin() + p2 + l2, s.end());
            return t;
        }
        return s;
    }
};

// ---------------------------------------------------------------- exacto
// Branch-and-bound en profundidad. Cota: para cada cliente no visitado i,
// t_i >= t + d(last, i), de modo que su término es al menos
// max{0, t + d(last,i) - alpha d(r,i)}^p. Análogo para la latencia (desempate).
static std::vector<int> exactBB(const Instance& I, const Params& P, Cost& best, long long& nodes, double timeLimit,
                                bool& timedOut) {
    const int n = I.n;
    const auto t0 = Clock::now();
    std::vector<int> path{0}, bestPath;
    std::vector<char> used(n + 1, 0);
    best = Cost{INFINITY, INFINITY};
    nodes = 0;
    timedOut = false;
    std::function<void(double, Cost)> dfs = [&](double t, Cost acc) {
        if (timedOut) return;
        if ((++nodes & 0xFFFF) == 0 && timeLimit > 0 && secondsSince(t0) > timeLimit) { timedOut = true; return; }
        const int last = path.back();
        if ((int)path.size() == n + 1) {
            if (better(acc, best)) { best = acc; bestPath = path; }
            return;
        }
        Cost lb = acc;
        for (int v = 1; v <= n; ++v)
            if (!used[v]) {
                const double tv = t + I.c[last][v];
                const double e = tv - P.alpha * I.d0[v];
                if (P.pInf()) lb.F = std::max(lb.F, e);
                else lb.F += penalty(e, P);
                lb.L += tv;
            }
        if (!better(lb, best)) return;
        // Ramificar primero por los clientes más cercanos.
        std::vector<int> cand;
        for (int v = 1; v <= n; ++v)
            if (!used[v]) cand.push_back(v);
        std::sort(cand.begin(), cand.end(), [&](int a, int b) { return I.c[last][a] < I.c[last][b]; });
        for (int v : cand) {
            const double tv = t + I.c[last][v];
            const double e = tv - P.alpha * I.d0[v];
            Cost nacc = acc;
            if (P.pInf()) nacc.F = std::max(nacc.F, e);
            else nacc.F += penalty(e, P);
            nacc.L += tv;
            used[v] = 1;
            path.push_back(v);
            dfs(tv, nacc);
            path.pop_back();
            used[v] = 0;
        }
    };
    dfs(0.0, Cost{0, 0});
    return bestPath;
}

// ---------------------------------------------------------------- selftest
static int selftest() {
    std::mt19937_64 rng(12345);
    std::uniform_real_distribution<double> U(0, 100);
    double maxRel = 0;
    long long checks = 0;
    for (int rep = 0; rep < 200; ++rep) {
        const int n = 5 + rep % 30;
        Instance I;
        I.n = n;
        std::vector<double> x(n + 1), y(n + 1);
        for (int i = 0; i <= n; ++i) { x[i] = U(rng); y[i] = U(rng); }
        I.c.assign(n + 1, std::vector<double>(n + 1));
        for (int i = 0; i <= n; ++i)
            for (int j = 0; j <= n; ++j) I.c[i][j] = std::hypot(x[i] - x[j], y[i] - y[j]);
        I.d0 = I.c[0];
        std::vector<int> s{0};
        for (int v = 1; v <= n; ++v) s.push_back(v);
        std::shuffle(s.begin() + 1, s.end(), rng);
        for (double p : {1.0, 2.0}) {
            Params P;
            P.alpha = 1.0;
            P.p = p;
            Evaluator ev(I, P, true);
            ev.load(s);
            for (int t = 0; t < NUM_NEIGH; ++t)
                forEachMove(n, (NType)t, [&](const Move& m) {
                    const Cost a = ev.evalMove(s, m);
                    const Cost b = ev.costOf(applyMove(s, m));
                    maxRel = std::max(maxRel, std::fabs(a.F - b.F) / (1 + std::fabs(b.F)));
                    maxRel = std::max(maxRel, std::fabs(a.L - b.L) / (1 + std::fabs(b.L)));
                    ++checks;
                });
        }
    }
    std::printf("selftest: %lld movimientos, error relativo máximo concat vs directo = %.3g\n", checks, maxRel);
    if (maxRel > 1e-9) { std::puts("selftest: FALLA"); return 1; }
    std::puts("selftest: OK");
    return 0;
}

// ---------------------------------------------------------------- salida
static void writeSolution(const Options& o, const Instance& I, const std::vector<int>& s, const Cost& c) {
    if (o.solOut.empty()) return;
    std::ofstream out(o.solOut);
    out.precision(17);
    out << "INSTANCE " << I.name << "\nALPHA " << o.P.alpha << "\nP " << (o.P.pInf() ? std::string("inf") : std::to_string(o.P.p))
        << "\nF " << c.F << "\nL " << c.L << "\nROUTE";
    for (size_t k = 1; k < s.size(); ++k) out << ' ' << s[k];
    out << '\n';
}

int main(int argc, char** argv) {
    try {
        Options o = parse(argc, argv);
        if (o.selftest) return selftest();
        if (o.inst.empty()) { usage(); return 2; }
        const Instance I = readInstance(o.inst);
        const auto t0 = Clock::now();
        if (o.exact) {
            Cost best;
            long long nodes;
            bool timedOut;
            auto s = exactBB(I, o.P, best, nodes, o.timeLimit, timedOut);
            std::printf("instance=%s n=%d alpha=%g p=%s mode=exact F=%.10g L=%.10g nodes=%lld time=%.3f optimal=%d\n",
                        I.name.c_str(), I.n, o.P.alpha, o.P.pInf() ? "inf" : std::to_string(o.P.p).c_str(), best.F,
                        best.L, nodes, secondsSince(t0), timedOut ? 0 : 1);
            writeSolution(o, I, s, best);
            return 0;
        }
        bool useConcat;
        if (o.eval == "concat") useConcat = true;
        else if (o.eval == "direct") useConcat = false;
        else if (o.eval == "auto") useConcat = (o.P.alpha == 1.0 && (o.P.p == 1.0 || o.P.p == 2.0));
        else throw std::runtime_error("--eval debe ser auto, concat o direct");
        Evaluator ev(I, o.P, useConcat);
        GilsRvnd alg(I, o, ev);
        Cost best;
        double tBest = 0;
        Stats st;
        auto s = alg.run(best, tBest, st);
        std::printf("instance=%s n=%d alpha=%g p=%s mode=gils eval=%s seed=%llu F=%.10g L=%.10g time=%.3f tbest=%.3f "
                    "iters=%lld\n",
                    I.name.c_str(), I.n, o.P.alpha, o.P.pInf() ? "inf" : std::to_string(o.P.p).c_str(),
                    useConcat ? "concat" : "direct", o.seed, best.F, best.L, secondsSince(t0), tBest, st.iterations);
        if (o.verbose)
            for (int t = 0; t < NUM_NEIGH; ++t)
                std::fprintf(stderr, "  %-5s exploraciones=%lld mejoras=%lld\n", neighName((NType)t), st.tried[t],
                             st.improved[t]);
        writeSolution(o, I, s, best);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "error: %s\n", e.what());
        return 1;
    }
}
