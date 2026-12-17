#include "localsearch.hpp"

#include <algorithm>
#include <stdexcept>

const char* neighName(NType t) {
    static const char* names[] = {"swap", "2opt", "or1", "or2", "or3"};
    return names[(int)t];
}

static int blockLen(NType t) { return t == NType::OROPT1 ? 1 : t == NType::OROPT2 ? 2 : 3; }

Evaluator::Evaluator(const Instance& I, const Params& P, bool useConcat) : I_(I), P_(P), concat_(useConcat) {
    if (concat_ && !concatAvailable())
        throw std::runtime_error("--eval concat solo es exacto con alpha=1 y p en {1,2}; use --eval direct");
}

bool Evaluator::concatAvailable() const { return P_.alpha == 1.0 && (P_.p == 1.0 || P_.p == 2.0); }

Sub Evaluator::single(int v) const {
    Sub s;
    s.first = s.last = v;
    if (v != 0) {
        s.W = 1;
        const double e = -P_.alpha * I_.d0[v];
        s.S1 = e;
        s.S2 = e * e;
    }
    return s;
}

Sub Evaluator::cat(const Sub& a, const Sub& b) const {
    Sub r;
    const double D = a.T + I_.c[a.last][b.first];
    r.T = D + b.T;
    r.W = a.W + b.W;
    r.C = a.C + b.W * D + b.C;
    r.S1 = a.S1 + b.S1 + b.W * D;
    r.S2 = a.S2 + b.S2 + 2 * D * b.S1 + b.W * D * D;
    r.first = a.first;
    r.last = b.last;
    return r;
}

Cost Evaluator::toCost(const Sub& s) const {
    return Cost{P_.p == 1.0 ? s.S1 : s.S2, s.C};
}

void Evaluator::load(const std::vector<int>& s) {
    if (!concat_) return;
    N_ = (int)s.size();
    sub_.assign((size_t)N_ * N_, Sub{});
    for (int a = 0; a < N_; ++a) {
        sub_[(size_t)a * N_ + a] = single(s[a]);
        for (int b = a + 1; b < N_; ++b) sub_[(size_t)a * N_ + b] = cat(sub(a, b - 1), single(s[b]));
        for (int b = a - 1; b >= 0; --b) sub_[(size_t)a * N_ + b] = cat(sub(a, b + 1), single(s[b]));
    }
}

Cost Evaluator::costOf(const std::vector<int>& s) const {
    return evalDirect(I_, std::vector<int>(s.begin() + 1, s.end()), P_);
}

// r[k] = {a,b}: rango de posiciones de la solución cargada; a>b es invertido.
// Un rango con a > n (n = N_-1) es vacío.
Cost Evaluator::evalRanges(const int (*r)[2], int k) const {
    const int n = N_ - 1;
    Sub acc = sub(r[0][0], r[0][1]);
    for (int q = 1; q < k; ++q) {
        if (r[q][0] > n) continue;
        acc = cat(acc, sub(r[q][0], r[q][1]));
    }
    return toCost(acc);
}

Cost Evaluator::evalMove(const std::vector<int>& s, const Move& m) const {
    if (!concat_) {
        auto t = applyMove(s, m);
        return costOf(t);
    }
    const int n = N_ - 1;
    const int i = m.i, j = m.j;
    switch (m.type) {
        case NType::SWAP:
            if (j == i + 1) {
                const int r[4][2] = {{0, i - 1}, {j, j}, {i, i}, {j + 1, n}};
                return evalRanges(r, 4);
            } else {
                const int r[5][2] = {{0, i - 1}, {j, j}, {i + 1, j - 1}, {i, i}, {j + 1, n}};
                return evalRanges(r, 5);
            }
        case NType::TWOOPT: {
            const int r[3][2] = {{0, i - 1}, {j, i}, {j + 1, n}};
            return evalRanges(r, 3);
        }
        default: {
            const int k = blockLen(m.type);
            if (j < i) {
                const int r[4][2] = {{0, j}, {i, i + k - 1}, {j + 1, i - 1}, {i + k, n}};
                return evalRanges(r, 4);
            } else {
                const int r[4][2] = {{0, i - 1}, {i + k, j}, {i, i + k - 1}, {j + 1, n}};
                return evalRanges(r, 4);
            }
        }
    }
}

bool Evaluator::bestMove(const std::vector<int>& s, NType t, const Cost& cur, Move& best, Cost& bestCost) const {
    bool found = false;
    bestCost = cur;
    forEachMove((int)s.size() - 1, t, [&](const Move& m) {
        Cost c = evalMove(s, m);
        if (better(c, bestCost)) {
            bestCost = c;
            best = m;
            found = true;
        }
    });
    return found;
}

std::vector<int> applyMove(const std::vector<int>& s, const Move& m) {
    std::vector<int> t = s;
    const int i = m.i, j = m.j;
    switch (m.type) {
        case NType::SWAP: std::swap(t[i], t[j]); break;
        case NType::TWOOPT: std::reverse(t.begin() + i, t.begin() + j + 1); break;
        default: {
            const int k = blockLen(m.type);
            if (j < i) std::rotate(t.begin() + j + 1, t.begin() + i, t.begin() + i + k);
            else std::rotate(t.begin() + i, t.begin() + i + k, t.begin() + j + 1);
        }
    }
    return t;
}
