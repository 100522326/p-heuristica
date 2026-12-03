#ifndef ENGINE_HPP
#define ENGINE_HPP

#include "graph.hpp"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

/**
 * @brief Coste infinito. Lo usamos para nodos aún no alcanzados o sin camino.
 */
inline constexpr double INF = std::numeric_limits<double>::infinity();

/**
 * @brief Valor del vector de padres para un nodo que no tiene padre.
 */
inline constexpr std::uint32_t NO_PARENT = std::numeric_limits<std::uint32_t>::max();

/**
 * @brief Un tramo del viaje de la parte 2: un vuelo concreto que cogemos.
 *
 * Con el aeropuerto de salida y la posición del vuelo en flights[from]
 * recuperamos todos sus datos (callsign, hora de salida, destino...).
 */
struct Leg {
    // Aeropuerto del que sale el vuelo
    std::uint32_t from;
    // Posición del vuelo dentro de g.flights[from]
    std::size_t flight_index;
    // Segundos desde el 1 de diciembre a las 00:00 UTC a los que llega
    std::uint32_t arrival_s;
};

/**
 * @brief Valor de hora para un aeropuerto al que aún no hemos llegado.
 */
inline constexpr std::uint32_t NO_TIME = std::numeric_limits<std::uint32_t>::max();

/**
 * @brief Resultado de una búsqueda y sus estadísticas.
 *
 * El coste es double porque en la parte 1 son kilómetros con decimales. En la
 * parte 2 es el tiempo total de viaje en segundos.
 */
struct EngineResult {
    // Coste del camino encontrado, INF si no hay solución
    double cost = INF;
    // Número de nodos expandidos
    std::uint64_t expansions = 0;
    // Número de nodos generados, es decir, metidos en abierta (sin contar el origen)
    std::uint64_t generated = 0;
    // Mayor número de nodos que ha llegado a tener abierta a la vez
    std::uint64_t max_open = 0;
    // Número de cubos que ha llegado a tener la lista abierta (ver abierta.hpp)
    std::uint64_t buckets = 0;
    // Ids de los aeropuertos del camino, desde el origen hasta el destino
    std::vector<std::uint32_t> path;
    // Solo parte 2: los vuelos que hay que coger, en orden
    std::vector<Leg> legs;

    /**
     * @brief Devuelve true si la búsqueda encontró un camino.
     */
    [[nodiscard]] bool found() const noexcept { return cost != INF; }
};

/**
 * @brief Tipo de las funciones heurísticas.
 *
 * Una heurística recibe el grafo, el nodo actual y el destino, y devuelve una
 * estimación del coste que falta para llegar.
 */
using Heuristic = double (*)(const Graph& g, std::uint32_t u, std::uint32_t target);

/**
 * @brief Primera heurística, para la parte 1: distancia en línea recta.
 *
 * Devuelve la distancia Haversine entre u y target. Es admisible porque el
 * camino más corto sobre una esfera es la línea recta, así que ninguna ruta
 * de vuelos puede ser más corta que ella. También es consistente por la
 * desigualdad triangular: h(u) <= d(u, v) + h(v).
 */
double heuristic_p1(const Graph& g, std::uint32_t u, std::uint32_t target);

/**
 * @brief Segunda heurística, para la parte 2 (la del tiempo).
 *
 * Devuelve, en segundos, lo que tardaríamos en recorrer la distancia Haversine
 * hasta target volando siempre a la velocidad máxima de todos los vuelos
 * (g.max_speed_km_s). Es admisible: cualquier ruta recorre como mínimo esa
 * distancia y no puede ir más rápido que el vuelo más veloz. Ignora las
 * esperas y las holguras, que solo pueden añadir tiempo, así que nunca se pasa.
 */
double heuristic_p2(const Graph& g, std::uint32_t u, std::uint32_t target);

/**
 * @brief Algoritmo de fuerza bruta para la parte 1.
 *
 * Es una búsqueda no informada: expande aeropuertos por orden de coste
 * acumulado sin ninguna estimación de lo que falta (Dijkstra). Explora en todas
 * direcciones y por eso es el punto de comparación de A*.
 */
EngineResult fuerza_bruta(const Graph& g, std::uint32_t origin, std::uint32_t target);

/**
 * @brief Dijkstra desde origin hasta target sobre g.routes, para la parte 1.
 *
 * Se para en cuanto saca target de la lista abierta.
 */
EngineResult find_shortest_path(const Graph& g, std::uint32_t origin, std::uint32_t target);

/**
 * @brief A* desde origin hasta target sobre g.routes, para la parte 1.
 *
 * Ordena la lista abierta por f(n) = g(n) + h(n), donde g(n) es el coste real
 * desde el origen hasta n y h(n) es lo que devuelve heuristic.
 *
 * @param heuristic Heurística a usar, por ejemplo heuristic_p1 o heuristic_p2
 */
EngineResult astar(const Graph& g, std::uint32_t origin, std::uint32_t target, Heuristic heuristic);

/**
 * @brief A* para la parte 2: minimiza el tiempo total de viaje.
 *
 * El estado es (aeropuerto, hora de llegada). Desde un aeropuerto se puede
 * coger cualquier vuelo que salga a partir de la hora de llegada más la
 * holgura (en el origen no hay holgura, solo hay que esperar a la hora de
 * inicio). Los horarios se repiten cada día.
 *
 * Llegar antes a un aeropuerto nunca es peor, porque siempre se puede esperar,
 * así que basta con quedarnos con la llegada más temprana a cada aeropuerto.
 * La lista cerrada sigue siendo un marcador por aeropuerto.
 *
 * @param start_s Hora de inicio, en segundos desde las 00:00 UTC del día 1
 * @param slack_s Holgura mínima entre aterrizar y despegar en una conexión
 * @param heuristic Estimación del tiempo que falta, p. ej. heuristic_p2
 * @return cost es el tiempo total en segundos y legs los vuelos a coger
 */
EngineResult astar_tiempo(const Graph& g, std::uint32_t origin, std::uint32_t target,
                          std::uint32_t start_s, std::uint32_t slack_s, Heuristic heuristic);

/**
 * @brief Algoritmo de fuerza bruta para la parte 2.
 *
 * Es astar_tiempo con h = 0: se expande por hora de llegada más temprana, sin
 * estimar lo que falta.
 */
EngineResult fuerza_bruta_tiempo(const Graph& g, std::uint32_t origin, std::uint32_t target,
                                 std::uint32_t start_s, std::uint32_t slack_s);

/**
 * @brief Reconstruye el camino a partir del vector de padres.
 *
 * Va desde target hacia atrás siguiendo parent hasta llegar a origin y luego
 * le da la vuelta.
 *
 * @return Camino desde origin hasta target, o vacío si no se llega a origin
 */
std::vector<std::uint32_t> reconstruct_path(const std::vector<std::uint32_t>& parent,
                                            std::uint32_t origin, std::uint32_t target);

#endif
