#include "instance.hpp"

#include <cmath>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>

Instance readInstance(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("no se puede abrir " + path);
    Instance I;
    std::string type, line;
    std::vector<std::string> data;
    bool inData = false;
    while (std::getline(in, line)) {
        auto h = line.find('#');
        if (h != std::string::npos) line = line.substr(0, h);
        std::istringstream ss(line);
        std::string key;
        if (!(ss >> key)) continue;
        if (inData) { data.push_back(line); continue; }
        if (key == "NAME") ss >> I.name;
        else if (key == "CUSTOMERS") ss >> I.n;
        else if (key == "TYPE") ss >> type;
        else if (key == "DATA") inData = true;
        else throw std::runtime_error("palabra clave desconocida: " + key);
    }
    const int N = I.n + 1;
    if (I.n <= 0 || (int)data.size() < N) throw std::runtime_error("instancia incompleta: " + path);
    const double INF = std::numeric_limits<double>::infinity();
    I.c.assign(N, std::vector<double>(N, INF));
    if (type == "EUC_2D") {
        std::vector<double> x(N), y(N);
        for (int i = 0; i < N; ++i) {
            std::istringstream ss(data[i]);
            ss >> x[i] >> y[i];
        }
        for (int i = 0; i < N; ++i)
            for (int j = 0; j < N; ++j) I.c[i][j] = std::hypot(x[i] - x[j], y[i] - y[j]);
    } else if (type == "EXPLICIT") {
        for (int i = 0; i < N; ++i) {
            std::istringstream ss(data[i]);
            for (int j = 0; j < N; ++j) {
                double v;
                if (!(ss >> v)) throw std::runtime_error("fila incompleta en la matriz");
                I.c[i][j] = (v < 0) ? INF : v;
            }
        }
    } else {
        throw std::runtime_error("TYPE desconocido: " + type);
    }
    for (int i = 0; i < N; ++i) I.c[i][i] = 0;
    // Cierre de caminos más cortos (Floyd–Warshall).
    for (int k = 0; k < N; ++k)
        for (int i = 0; i < N; ++i) {
            const double cik = I.c[i][k];
            if (cik == INF) continue;
            for (int j = 0; j < N; ++j)
                if (cik + I.c[k][j] < I.c[i][j]) I.c[i][j] = cik + I.c[k][j];
        }
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j)
            if (I.c[i][j] == INF) throw std::runtime_error("grafo no fuertemente conexo");
    I.d0 = I.c[0];
    if (I.name.empty()) I.name = path;
    return I;
}
