#include <chrono>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

#include "../include/engine.hpp"
#include "../include/graph.hpp"

/**
 * @brief Si es true, en la parte 2 se escribe también el nombre de la aerolínea
 * delante del callsign (por ejemplo "Austrian AUA7D"). El enunciado describe
 * solo el callsign, pero uno de sus ejemplos lleva también la aerolínea.
 */
constexpr bool INCLUDE_AIRLINE = false;

/**
 * @brief Formas de ejecutar el programa. Las elige el primer argumento.
 */
enum class Mode {
    FuerzaBruta,       // Parte 1, sin heurística
    Heuristica,        // Parte 1, A* con heuristic_p1
    Tiempo,            // Parte 2, sin heurística
    TiempoHeuristica   // Parte 2, A* con heuristic_p2 (para comparar en la memoria)
};

/**
 * @brief Convierte el texto del primer argumento en un modo.
 *
 * @param name Texto recibido por línea de comandos
 * @param mode Aquí se guarda el modo si es válido
 * @return false si el texto no corresponde a ningún modo
 */
bool parse_mode(const std::string& name, Mode& mode) {
    if (name == "fuerza-bruta") mode = Mode::FuerzaBruta;
    else if (name == "heuristica") mode = Mode::Heuristica;
    else if (name == "tiempo") mode = Mode::Tiempo;
    else if (name == "tiempo-heuristica") mode = Mode::TiempoHeuristica;
    else return false;
    return true;
}

/**
 * @brief Convierte una hora HH:MM en segundos desde las 00:00.
 *
 * @param text Hora con dos dígitos para horas y minutos, por ejemplo 08:30
 * @return Segundos, o -1 si el formato no es válido
 */
long parse_hhmm(const std::string& text) {
    if (text.size() != 5 || text[2] != ':') return -1;
    for (const std::size_t i : {0u, 1u, 3u, 4u}) {
        if (text[i] < '0' || text[i] > '9') return -1;
    }
    const int h = (text[0] - '0') * 10 + (text[1] - '0');
    const int m = (text[3] - '0') * 10 + (text[4] - '0');
    if (h > 23 || m > 59) return -1;
    return h * 3600L + m * 60L;
}

/**
 * @brief Escribe una hora del día en formato HH:MM.
 *
 * Si la hora pasa de 24 h (llegadas del día siguiente) se queda solo con la
 * hora del día, porque el formato del enunciado no tiene sitio para la fecha.
 *
 * @param seconds Segundos desde el 1 de diciembre a las 00:00 UTC
 */
std::string format_hhmm(std::uint32_t seconds) {
    const std::uint32_t tod = seconds % SECONDS_PER_DAY;
    char buf[8];
    std::snprintf(buf, sizeof(buf), "%02u:%02u", tod / 3600, (tod % 3600) / 60);
    return buf;
}

/**
 * @brief Muestra por pantalla las estadísticas de la búsqueda.
 *
 * Van por la salida de errores para que la salida estándar solo lleve la
 * solución en el formato que pide el enunciado.
 *
 * @param res Resultado de la búsqueda
 * @param seconds Tiempo que ha tardado la búsqueda en segundos
 * @param time_problem true en la parte 2, donde el coste son segundos de viaje
 */
void print_stats(const EngineResult& res, double seconds, bool time_problem) {
    // Nodos expandidos por segundo
    const double rate = (seconds > 0.0) ? (static_cast<double>(res.expansions) / seconds) : 0.0;

    if (!res.found()) {
        std::cerr << "No se encontró solución (destino inalcanzable)\n";
    } else if (time_problem) {
        std::cerr << "Solución óptima encontrada con tiempo de viaje: " << res.cost / 60.0 << " min\n";
    } else {
        std::cerr << "Solución óptima encontrada con coste: " << res.cost << "\n";
    }

    // 6 decimales: muchas búsquedas tardan menos de un milisegundo
    std::cerr << std::fixed << std::setprecision(6);
    std::cerr << "Tiempo de ejecución: " << seconds << " s\n";
    std::cerr << std::setprecision(4);
    std::cerr << "# expansiones: " << res.expansions << " (" << rate << " nodes/sec)\n";
    std::cerr << "# generados: " << res.generated << "\n";
    std::cerr << "# máximo en abierta: " << res.max_open << "\n";
    std::cerr << "# cubos de abierta: " << res.buckets << "\n";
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
 * Si no hay solución no escribe nada.
 *
 * @param out Donde escribir, la pantalla o un fichero
 */
void write_solution_p1(std::ostream& out, const Graph& g, const EngineResult& res) {
    if (!res.found()) return;

    out << std::fixed << std::setprecision(2) << res.cost << "\n";
    for (std::size_t i = 0; i < res.path.size(); ++i) {
        if (i > 0) out << " - ";
        out << g.airports[res.path[i]].iata;
    }
    out << "\n";
}

/**
 * @brief Escribe la solución en el formato que pide la parte 2 (la del tiempo).
 *
 * Una línea por vuelo, con origen, destino, callsign y horas de salida y
 * llegada en UTC, por ejemplo:
 *
 * ```text
 * MAD - VIE IBE31ZM 08:13 - 10:36
 * VIE - KSC AUA7D 12:27 - 13:04
 * ```
 *
 * Si no hay solución, o si origen y destino son el mismo, no escribe nada.
 *
 * @param out Donde escribir, la pantalla o un fichero
 */
void write_solution_p2(std::ostream& out, const Graph& g, const EngineResult& res) {
    if (!res.found()) return;

    for (const Leg& leg : res.legs) {
        const Flight& f = g.flights[leg.from][leg.flight_index];
        out << g.airports[leg.from].iata << " - " << g.airports[f.to].iata << " ";
        if (INCLUDE_AIRLINE) out << f.airline_name << " ";
        out << f.callsign << " "
            << format_hhmm(f.departure_s) << " - " << format_hhmm(leg.arrival_s) << "\n";
    }
}

/**
 * @brief Guarda la solución en el fichero de salida.
 *
 * Si no hay solución el fichero se crea vacío.
 *
 * @param time_problem true para el formato de la parte 2, false para el de la parte 1
 */
void save_solution(const std::string& out_path, const Graph& g, const EngineResult& res,
                   bool time_problem) {
    std::ofstream out(out_path);
    if (!out) {
        std::cerr << "Error: No se pudo crear el archivo " << out_path << "\n";
        return;
    }
    if (time_problem) {
        write_solution_p2(out, g, res);
    } else {
        write_solution_p1(out, g, res);
    }
}

/**
 * @brief Punto de entrada. Se ejecuta como ./app <modo> <fichero-entrada> <fichero-salida>.
 *
 * Los modos son fuerza-bruta, heuristica, tiempo y tiempo-heuristica. Los
 * scripts de Python eligen el modo, así que normalmente no se llama a mano.
 *
 * El fichero de entrada tiene una línea por dato:
 * 1. Código IATA del aeropuerto de origen.
 * 2. Código IATA del aeropuerto de destino.
 * 3. Solo en la parte 2, la hora de inicio en formato HH:MM.
 * 4. Solo en la parte 2, la holgura entre vuelos en minutos.
 *
 * Como pide el enunciado, vertices.csv y edges.csv se leen del directorio
 * desde el que se ejecuta el programa.
 *
 * @return 0 si todo va bien, 1 si hay algún error
 */
int main(int argc, char* argv[]) {
    if (argc != 4) {
        std::cerr << "Uso: " << argv[0]
                  << " <fuerza-bruta|heuristica|tiempo|tiempo-heuristica> <fichero-entrada> <fichero-salida>\n";
        return 1;
    }

    Mode mode;
    if (!parse_mode(argv[1], mode)) {
        std::cerr << "Error: modo desconocido '" << argv[1] << "'\n";
        return 1;
    }
    const std::string in_path = argv[2];
    const std::string out_path = argv[3];
    const bool time_problem = (mode == Mode::Tiempo || mode == Mode::TiempoHeuristica);

    try {
        std::ifstream in(in_path);
        if (!in) throw std::runtime_error("No se pudo abrir " + in_path);

        std::string origin_iata, target_iata;
        in >> origin_iata >> target_iata;
        if (!in) throw std::runtime_error("El fichero de entrada necesita origen y destino");

        // Estos dos datos solo existen en el fichero de la parte 2
        std::uint32_t start_s = 0;
        std::uint32_t slack_s = 0;
        if (time_problem) {
            std::string start_text;
            long slack_min = -1;
            in >> start_text;
            const long start = parse_hhmm(start_text);
            if (start < 0) throw std::runtime_error("Hora de inicio inválida, se espera HH:MM");
            in >> slack_min;
            if (!in || slack_min < 0) throw std::runtime_error("La holgura debe ser un número de minutos >= 0");
            start_s = static_cast<std::uint32_t>(start);
            slack_s = static_cast<std::uint32_t>(slack_min) * 60;
        }

        Graph g = Graph::build_from_files("vertices.csv", "edges.csv");

        std::cerr << "# aeropuertos: " << g.n_vertex << "\n";
        std::cerr << "# conexiones (parte 1): " << g.n_routes << "\n";
        std::cerr << "# vuelos (parte 2): " << g.n_flights
                  << " (descartados " << g.n_self_loops_discarded << " con origen == destino)\n";

        const auto origin = g.find_airport(origin_iata);
        const auto target = g.find_airport(target_iata);
        if (!origin || !target) {
            std::cerr << "Error: aeropuerto desconocido (" << origin_iata << " / " << target_iata << ")\n";
            return 1;
        }

        // Solo medimos el tiempo de la búsqueda, no el de cargar el grafo
        const auto t0 = std::chrono::steady_clock::now();
        EngineResult res;
        switch (mode) {
            case Mode::FuerzaBruta:
                res = fuerza_bruta(g, *origin, *target);
                break;
            case Mode::Heuristica:
                res = astar(g, *origin, *target, heuristic_p1);
                break;
            case Mode::Tiempo:
                res = fuerza_bruta_tiempo(g, *origin, *target, start_s, slack_s);
                break;
            case Mode::TiempoHeuristica:
                res = astar_tiempo(g, *origin, *target, start_s, slack_s, heuristic_p2);
                break;
        }
        const auto t1 = std::chrono::steady_clock::now();

        // La solución sale por pantalla y también al fichero
        if (time_problem) {
            write_solution_p2(std::cout, g, res);
        } else {
            write_solution_p1(std::cout, g, res);
        }
        print_stats(res, std::chrono::duration<double>(t1 - t0).count(), time_problem);
        save_solution(out_path, g, res, time_problem);
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
