# Visualizador del vendedor viajero (TSP)

App web en un solo archivo (`index.html`, sin dependencias) con dos visualizadores.

## Vendedor viajero (TSP)

- Toca o haz clic en el lienzo para agregar ciudades, o genera al azar la cantidad que elijas (3 a 300).
- **Vecino más cercano** construye una ruta inicial y la dibuja paso a paso.
- **Mejorar con 2-opt** elimina cruces uno a uno, mostrando en rojo las aristas que salen y en verde las que entran.
- **Mejorar con 3-opt** quita tres aristas a la vez y prueba las 7 formas de reconectar los tramos.
- Muestra la distancia total y cuánto mejoró la ruta respecto de la inicial.

## Quicksort (pestaña «Quicksort»)

- Escribe una lista (2 a 12 enteros) o genera una aleatoria.
- Avanza paso a paso, retrocede, salta con la barra de pasos o reprodúcelo automáticamente.
- Muestra el árbol de llamadas recursivas: el pivote 🍒, la partición en ≤ pivote y > pivote, y cómo cada sublista queda ordenada.
- **Modo «Practicar»**: tú haces los movimientos de `partition` como en el código: «Avanzar i», intercambiar (clic en dos celdas) y «Avanzar j». Si haces un movimiento que no corresponde (por ejemplo, avanzar j cuando tocaba avanzar i o intercambiar), se marca el error, se explica por qué y puedes reintentar. Al final ves tus aciertos y errores.
- Resalta la línea del código Python (`quicksort` y `partition` de Lomuto) que se ejecuta en cada paso.

Link directo: https://rilianx.github.io/test_claude/#quicksort

Funciona en el celular y en el escritorio.

**Demo:** https://rilianx.github.io/test_claude/
