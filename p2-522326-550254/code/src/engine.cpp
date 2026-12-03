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
double heuristic_p1(const Graph& g, std::uint32_t u, std::uint32_t target) {
    // La línea recta es lo mínimo que hay que recorrer, así que nunca nos pasamos
    return g.haversine_km(u, target);
}

// Documentación en engine.hpp
double heuristic_p2(const Graph& g, std::uint32_t u, std::uint32_t target) {
    // Si nunca hemos visto un vuelo con velocidad no podemos estimar nada
    if (g.max_speed_km_s <= 0.0) return 0.0;
    // Tiempo mínimo = distancia en línea recta / velocidad máxima
    return g.haversine_km(u, target) / g.max_speed_km_s;
}

// Documentación en engine.hpp
EngineResult fuerza_bruta(const Graph& g, std::uint32_t origin, std::uint32_t target) {
    // Sin heurística, A* se comporta como una búsqueda no informada
    return find_shortest_path(g, origin, target);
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
                ++res.generated;
                if (abierta.size() > res.max_open) res.max_open = abierta.size();
                if (abierta.num_cubos() > res.buckets) res.buckets = abierta.num_cubos();
            }
        }
    }

    // Abierta se ha vaciado sin llegar al destino, así que no hay camino
    return res;
}

// Documentación en engine.hpp
EngineResult astar_tiempo(const Graph& g, std::uint32_t origin, std::uint32_t target,
                          std::uint32_t start_s, std::uint32_t slack_s, Heuristic heuristic) {
    const std::uint32_t n = g.n_vertex;

    // arrival[v] es la hora más temprana a la que sabemos llegar a v
    std::vector<std::uint32_t> arrival(n, NO_TIME);
    arrival[origin] = start_s;

    // Para reconstruir los vuelos: de qué aeropuerto venimos y qué vuelo cogimos
    std::vector<std::uint32_t> parent(n, NO_PARENT);
    std::vector<std::size_t> parent_flight(n, 0);

    Abierta abierta;
    Cerrada cerrada(n);

    EngineResult res{};

    // f(origen) = hora de inicio + h(origen)
    abierta.push(Estado{origin, start_s}, start_s + heuristic(g, origin, target));

    while (!abierta.is_empty()) {
        const Estado actual = abierta.pop();
        const std::uint32_t u = actual.aeropuerto;

        // Igual que en la parte 1, solo expandimos la primera copia de cada aeropuerto
        if (!cerrada.try_close(actual)) continue;

        if (u == target) {
            res.cost = static_cast<double>(actual.tiempo - start_s);
            res.path = reconstruct_path(parent, origin, target);
            // Los vuelos salen de ir hacia atrás por parent, igual que el camino
            for (std::uint32_t v = target; v != origin; v = parent[v]) {
                res.legs.push_back({parent[v], parent_flight[v], arrival[v]});
            }
            // Los hemos sacado desde el final, así que les damos la vuelta
            for (std::size_t i = 0, j = res.legs.size(); i + 1 < j; ++i, --j) {
                const Leg tmp = res.legs[i];
                res.legs[i] = res.legs[j - 1];
                res.legs[j - 1] = tmp;
            }
            return res;
        }

        ++res.expansions;

        // Hora a partir de la cual podemos despegar. En el origen basta con la
        // hora de inicio, en cualquier otro sitio hay que dejar la holgura.
        const std::uint32_t ready = (u == origin) ? actual.tiempo : actual.tiempo + slack_s;
        const std::uint32_t day = ready / SECONDS_PER_DAY;

        const auto& out = g.flights[u];
        const std::size_t first = g.first_flight_at_or_after(u, ready % SECONDS_PER_DAY);

        // Recorremos todos los vuelos del aeropuerto una vez, empezando por el
        // primero que podemos coger hoy. Al llegar al final seguimos por el
        // principio de la lista, que son los vuelos de mañana. Más allá no hace
        // falta mirar, porque un vuelo de pasado mañana es el de mañana pero
        // 24 horas más tarde.
        for (std::size_t k = 0; k < out.size(); ++k) {
            std::size_t idx = first + k;
            std::uint32_t flight_day = day;
            if (idx >= out.size()) {
                idx -= out.size();
                ++flight_day;
            }

            const Flight& f = out[idx];
            if (cerrada.contains(Estado{f.to})) continue;

            const std::uint32_t arr = flight_day * SECONDS_PER_DAY + f.departure_s + f.duration_s;

            // Solo nos interesa si llegamos antes que por cualquier otro vuelo anterior
            if (arr < arrival[f.to]) {
                arrival[f.to] = arr;
                parent[f.to] = u;
                parent_flight[f.to] = idx;
                abierta.push(Estado{f.to, arr}, arr + heuristic(g, f.to, target));
                ++res.generated;
                if (abierta.size() > res.max_open) res.max_open = abierta.size();
                if (abierta.num_cubos() > res.buckets) res.buckets = abierta.num_cubos();
            }
        }
    }

    // Abierta se ha vaciado sin llegar al destino
    return res;
}

// Documentación en engine.hpp
EngineResult fuerza_bruta_tiempo(const Graph& g, std::uint32_t origin, std::uint32_t target,
                                 std::uint32_t start_s, std::uint32_t slack_s) {
    return astar_tiempo(g, origin, target, start_s, slack_s, zero_heuristic);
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
