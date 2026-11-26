#include "../include/engine.hpp"
#include "../include/abierta.hpp"
#include "../include/cerrada.hpp"
#include "../include/estado.hpp"

namespace {

/**
 * @brief Heurística que siempre devuelve 0.
 *
 * Con h = 0, A* ordena la lista abierta solo por g(n), que es justo lo que
 * hace Dijkstra. La usa find_shortest_path.
 */
double zero_heuristic(const Graph&, std::uint32_t, std::uint32_t) {
    return 0.0;
}

} // namespace

// Documentación en engine.hpp
double heuristic_p1(const Graph&, std::uint32_t, std::uint32_t) {
    // TODO
    return 0.0;
}

// Documentación en engine.hpp
double heuristic_p2(const Graph&, std::uint32_t, std::uint32_t) {
    // TODO
    return 0.0;
}

// Documentación en engine.hpp
EngineResult fuerza_bruta(const Graph&, std::uint32_t, std::uint32_t) {
    // TODO
    return {};
}

// Documentación en engine.hpp
EngineResult find_shortest_path(const Graph& g, std::uint32_t origin, std::uint32_t target) {
    // Dijkstra es A* con h = 0, así no repetimos el mismo bucle dos veces
    return astar(g, origin, target, zero_heuristic);
}

// Documentación en engine.hpp
EngineResult astar(const Graph& g, std::uint32_t origin, std::uint32_t target, Heuristic heuristic) {
    const std::uint32_t n = g.n_vertex;

    // g_score[v] es el coste del mejor camino que conocemos hasta v
    std::vector<double> g_score(n, INF);
    g_score[origin] = 0.0;

    // parent[v] es el aeropuerto desde el que llegamos a v por ese camino
    std::vector<std::uint32_t> parent(n, NO_PARENT);

    Abierta abierta;
    Cerrada cerrada(n);

    EngineResult res{};

    // f(origen) = 0 + h(origen)
    abierta.push(Estado{origin}, heuristic(g, origin, target));

    while (!abierta.is_empty()) {
        // Sacamos el estado con menor f(n)
        const Estado actual = abierta.pop();
        const std::uint32_t u = actual.aeropuerto;

        // Un mismo aeropuerto puede estar varias veces en abierta si mejoramos
        // su coste. Solo expandimos la primera copia que sale.
        if (!cerrada.try_close(actual)) continue;

        // Con una heurística admisible y consistente, el primer camino que
        // saca el destino de abierta es el óptimo
        if (u == target) {
            res.cost = g_score[u];
            res.path = reconstruct_path(parent, origin, target);
            return res;
        }

        ++res.expansions;

        for (const Route& route : g.routes[u]) {
            const Estado vecino{route.to};

            if (cerrada.contains(vecino)) continue;

            const double new_g = g_score[u] + route.distance_km;

            // Solo metemos el vecino en abierta si este camino es mejor que el que teníamos
            if (new_g < g_score[route.to]) {
                g_score[route.to] = new_g;
                parent[route.to] = u;
                // f(n) = g(n) + h(n)
                abierta.push(vecino, new_g + heuristic(g, route.to, target));
            }
        }
    }

    // Abierta se ha vaciado sin llegar al destino, así que no hay camino
    return res;
}

// Documentación en engine.hpp
std::vector<std::uint32_t> reconstruct_path(const std::vector<std::uint32_t>& parent,
                                            std::uint32_t origin, std::uint32_t target) {
    // Recorremos el camino al revés, desde el destino hasta el origen
    std::vector<std::uint32_t> reversed;
    std::uint32_t curr = target;
    while (curr != origin) {
        // Nos hemos quedado sin padres antes de llegar al origen
        if (curr == NO_PARENT) return {};
        reversed.push_back(curr);
        curr = parent[curr];
    }
    reversed.push_back(origin);

    // Le damos la vuelta para que empiece en el origen
    std::vector<std::uint32_t> path;
    for (std::size_t i = reversed.size(); i > 0; --i) {
        path.push_back(reversed[i - 1]);
    }
    return path;
}
