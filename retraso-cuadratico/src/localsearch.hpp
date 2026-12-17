// Vecindarios de GILS-RVND (Silva et al. 2012) y evaluación de movimientos.
//
// Una solución es s = [0, c1, ..., cn] (camino abierto que parte del depósito,
// sin retorno). Cada movimiento se evalúa de dos maneras:
//   - "concat": concatenación de subsecuencias en O(1). Para cada subsecuencia
//     sigma se guardan T (duración), W (n.º de clientes), C (latencia si empieza
//     en 0), S1 = sum e_i y S2 = sum e_i^2, con e_i = (llegada local) - alpha d(r,i).
//     Al concatenar con desfase D = T(sigma) + c(last, first'):
//        S1 = S1 + S1' + W' D,   S2 = S2 + S2' + 2 D S1' + W' D^2.
//     Es exacto solo si alpha = 1 (entonces e_i >= 0 al final y no hace falta el
//     max{0,.}) y p en {1, 2}.
//   - "direct": aplica el movimiento a una copia y evalúa en O(n). Vale para
//     cualquier (alpha, p) y sirve para verificar "concat".
#pragma once
#include <vector>

#include "instance.hpp"
#include "objective.hpp"

enum class NType { SWAP = 0, TWOOPT = 1, OROPT1 = 2, OROPT2 = 3, OROPT3 = 4 };
constexpr int NUM_NEIGH = 5;
const char* neighName(NType t);

struct Move {
    NType type;
    int i, j;
};

struct Sub {
    double T = 0, C = 0, W = 0, S1 = 0, S2 = 0;
    int first = 0, last = 0;
};

class Evaluator {
public:
    Evaluator(const Instance& I, const Params& P, bool useConcat);
    bool concatAvailable() const;   // alpha == 1 y p in {1,2}
    bool usingConcat() const { return concat_; }

    void load(const std::vector<int>& s);   // reconstruye estructuras para s
    Cost costOf(const std::vector<int>& s) const;
    Cost evalMove(const std::vector<int>& s, const Move& m) const;

    // Busca el mejor movimiento de mejora del vecindario t. Devuelve true si existe.
    bool bestMove(const std::vector<int>& s, NType t, const Cost& cur, Move& best, Cost& bestCost) const;

private:
    const Instance& I_;
    Params P_;
    bool concat_;
    int N_ = 0;                                 // tamaño de s (n+1)
    std::vector<Sub> sub_;                      // sub_[a*N_+b]; a>b = invertida
    const Sub& sub(int a, int b) const { return sub_[(size_t)a * N_ + b]; }
    Sub single(int v) const;
    Sub cat(const Sub& a, const Sub& b) const;
    Cost toCost(const Sub& s) const;
    Cost evalRanges(const int (*r)[2], int k) const;
};

// Aplica el movimiento m sobre s (devuelve la nueva secuencia).
std::vector<int> applyMove(const std::vector<int>& s, const Move& m);

// Recorre todos los movimientos válidos del vecindario t.
template <class F>
void forEachMove(int n, NType t, F&& f) {
    switch (t) {
        case NType::SWAP:
        case NType::TWOOPT:
            for (int i = 1; i <= n; ++i)
                for (int j = i + 1; j <= n; ++j) f(Move{t, i, j});
            break;
        default: {
            const int k = (t == NType::OROPT1) ? 1 : (t == NType::OROPT2) ? 2 : 3;
            for (int i = 1; i + k - 1 <= n; ++i)
                for (int j = 0; j <= n; ++j)
                    if (j < i - 1 || j >= i + k) f(Move{t, i, j});
        }
    }
}
