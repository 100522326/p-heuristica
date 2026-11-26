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
 * @brief Resultado de una búsqueda y sus estadísticas.
 *
 * El coste es double porque en la parte 1 son kilómetros con decimales.
 */
struct EngineResult {
    // Coste del camino encontrado, INF si no hay solución
    double cost = INF;
    // Número de nodos expandidos
    std::uint64_t expansions = 0;
    // Ids de los aeropuertos del camino, desde el origen hasta el destino
    std::vector<std::uint32_t> path;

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
 * @brief Primera heurística.
 *
 * Para que A* encuentre el óptimo tiene que ser admisible, es decir, no puede
 * pasarse nunca del coste real que falta hasta target.
 *
 * Por ahora devuelve 0, y con h = 0 A* hace lo mismo que Dijkstra.
 */
double heuristic_p1(const Graph& g, std::uint32_t u, std::uint32_t target);

/**
 * @brief Segunda heurística.
 *
 * Igual que heuristic_p1, tiene que ser admisible. Por ahora devuelve 0.
 */
double heuristic_p2(const Graph& g, std::uint32_t u, std::uint32_t target);

/**
 * @brief Algoritmo de fuerza bruta.
 *
 * Todavía no hemos decidido qué algoritmo usar. Por ahora devuelve un
 * resultado sin solución.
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
