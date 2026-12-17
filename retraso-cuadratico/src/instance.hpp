// Lectura de instancias y cierre de caminos más cortos.
//
// Formato (texto, una palabra clave por línea; '#' inicia comentario):
//   NAME <nombre>
//   CUSTOMERS <n>            clientes 1..n; el nodo 0 es el depósito r
//   TYPE EUC_2D | EXPLICIT
//   DATA
//   EUC_2D:   n+1 líneas "x y" (la primera es el depósito)
//   EXPLICIT: n+1 filas de n+1 tiempos c_uv (asimétricos permitidos;
//             un valor negativo significa "sin arco")
//
// Tras leer, la matriz se cierra con Floyd–Warshall: c[u][v] pasa a ser la
// distancia de camino más corto d(u,v). Así t_i >= d(r,i) siempre se cumple.
#pragma once
#include <string>
#include <vector>

struct Instance {
    std::string name;
    int n = 0;                                 // número de clientes
    std::vector<std::vector<double>> c;        // (n+1)x(n+1), ya cerrada
    std::vector<double> d0;                    // d0[i] = d(r,i)
};

Instance readInstance(const std::string& path);
