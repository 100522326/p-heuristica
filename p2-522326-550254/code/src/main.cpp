#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

#include "../include/engine.hpp"
#include "../include/graph.hpp"

/**
 * @brief Muestra por pantalla el resultado de la búsqueda y sus estadísticas.
 *
 * @param res Resultado de la búsqueda
 * @param seconds Tiempo que ha tardado la búsqueda en segundos
 */
void print_stats(const EngineResult& res, double seconds) {
    // Nodos expandidos por segundo
    const double rate = (seconds > 0.0) ? (static_cast<double>(res.expansions) / seconds) : 0.0;

    if (res.found()) {
        std::cout << "Solución óptima encontrada con coste: " << res.cost << "\n";
    } else {
        std::cout << "No se encontró solución (destino inalcanzable)\n";
    }

    std::cout << std::fixed << std::setprecision(4);
    std::cout << "Tiempo de ejecución: " << seconds << " s\n";
    std::cout << "# expansiones: " << res.expansions << " (" << rate << " nodes/sec)\n";
}

/**
 * @brief Escribe la solución en el formato que pide la parte 1.
 *
 * La primera línea es la distancia total con 2 decimales y la segunda el
 * recorrido, por ejemplo:
 *
 * ```text
 * 1880.56
 * MAD - VIE - KSC - BTS
 * ```
 *
 * Si no hay solución el fichero se crea vacío.
 */
void save_solution_p1(const std::string& out_path, const Graph& g, const EngineResult& res) {
    std::ofstream out(out_path);
    if (!out) {
        std::cerr << "Error: No se pudo crear el archivo " << out_path << "\n";
        return;
    }
    if (!res.found()) return;

    out << std::fixed << std::setprecision(2) << res.cost << "\n";
    for (std::size_t i = 0; i < res.path.size(); ++i) {
        if (i > 0) out << " - ";
        out << g.airports[res.path[i]].iata;
    }
    out << "\n";
}

/**
 * @brief Punto de entrada. Se ejecuta como ./app <fichero-entrada> <fichero-salida>.
 *
 * El fichero de entrada tiene una línea por dato:
 * 1. Código IATA del aeropuerto de origen.
 * 2. Código IATA del aeropuerto de destino.
 * 3. Solo en la parte 2, la hora de inicio en formato HH:MM.
 * 4. Solo en la parte 2, la holgura entre vuelos en minutos.
 *
 * Por ahora solo leemos las dos primeras líneas.
 *
 * Como pide el enunciado, vertices.csv y edges.csv se leen del directorio
 * desde el que se ejecuta el programa.
 *
 * @return 0 si todo va bien, 1 si hay algún error
 */
int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Uso: " << argv[0] << " <fichero-entrada> <fichero-salida>\n";
        return 1;
    }

    const std::string in_path = argv[1];
    const std::string out_path = argv[2];

    try {
        std::ifstream in(in_path);
        if (!in) throw std::runtime_error("No se pudo abrir " + in_path);

        std::string origin_iata, target_iata;
        in >> origin_iata >> target_iata;

        Graph g = Graph::build_from_files("vertices.csv", "edges.csv");

        std::cout << "# aeropuertos: " << g.n_vertex << "\n";
        std::cout << "# conexiones (parte 1): " << g.n_routes << "\n";
        std::cout << "# vuelos (parte 2): " << g.n_flights
                  << " (descartados " << g.n_self_loops_discarded << " con origen == destino)\n";

        const auto origin = g.find_airport(origin_iata);
        const auto target = g.find_airport(target_iata);
        if (!origin || !target) {
            std::cerr << "Error: aeropuerto desconocido (" << origin_iata << " / " << target_iata << ")\n";
            return 1;
        }

        // Solo medimos el tiempo de la búsqueda, no el de cargar el grafo
        const auto t0 = std::chrono::steady_clock::now();
        EngineResult res = fuerza_bruta(g, *origin, *target);
        const auto t1 = std::chrono::steady_clock::now();

        print_stats(res, std::chrono::duration<double>(t1 - t0).count());
        save_solution_p1(out_path, g, res);
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
