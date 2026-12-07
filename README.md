# Visualizador del vendedor viajero (TSP)

App web en un solo archivo (`index.html`, sin dependencias) para jugar con el problema del vendedor viajero:

- Toca o haz clic en el lienzo para agregar ciudades, o genera al azar la cantidad que elijas (3 a 300).
- **Vecino más cercano** construye una ruta inicial y la dibuja paso a paso.
- **Mejorar con 2-opt** elimina cruces uno a uno, mostrando en rojo las aristas que salen y en verde las que entran.
- **Mejorar con 3-opt** quita tres aristas a la vez y prueba las 7 formas de reconectar los tramos.
- Muestra la distancia total y cuánto mejoró la ruta respecto de la inicial.

Funciona en el celular y en el escritorio.

**Demo:** https://rilianx.github.io/test_claude/
