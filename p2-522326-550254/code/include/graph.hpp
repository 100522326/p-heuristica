#ifndef GRAPH_HPP
#define GRAPH_HPP

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

/**
 * @brief Segundos que tiene un día.
 *
 * Guardamos todas las horas en segundos contados desde el 1 de diciembre de
 * 2022 a las 00:00:00 UTC.
 */
inline constexpr std::uint32_t SECONDS_PER_DAY = 86400;

/**
 * @brief Número de códigos IATA posibles con 3 letras de la A a la Z.
 */
inline constexpr std::size_t IATA_SLOTS = 26 * 26 * 26;

/**
 * @brief Valor que ponemos en iata_to_id cuando un código no tiene aeropuerto.
 */
inline constexpr std::uint32_t NO_AIRPORT = 0xFFFFFFFF;

/**
 * @brief Radio medio de la Tierra en km.
 *
 * Es el mismo valor que usa el README de los datos para calcular la columna
 * haversine_km, así que nuestras distancias coinciden con las del CSV.
 */
inline constexpr double EARTH_RADIUS_KM = 6371.0088;

/**
 * @brief Aeropuerto, es decir, un vértice del grafo. Sale de vertices.csv.
 */
struct Airport {
    // Código IATA, por ejemplo MAD. Es lo que llega en el fichero de entrada.
    std::string iata;
    std::string name;
    std::string city;
    std::string country;
    // Latitud y longitud en grados
    double lat{};
    double lon{};
};

/**
 * @brief Arista de la parte 1, una conexión directa entre dos aeropuertos.
 *
 * En edges.csv hay muchos vuelos entre el mismo par de aeropuertos. En la
 * parte 1 no importan las horas y todos esos vuelos miden lo mismo, así que
 * guardamos una sola arista por cada par origen y destino.
 */
struct Route {
    // Id del aeropuerto de destino
    std::uint32_t to;
    // Distancia Haversine en km, sacada de la columna haversine_km
    double distance_km;
};

/**
 * @brief Arista de la parte 2, un vuelo concreto con su horario.
 *
 * Todos los vuelos salen el 1 de diciembre, así que departure_s está entre 0
 * y 86399. Algunos llegan el día 2, por eso guardamos la duración en vez de la
 * hora de llegada. La llegada es departure_s + duration_s.
 */
struct Flight {
    // Id del aeropuerto de destino
    std::uint32_t to;
    // Hora de salida en segundos desde las 00:00 UTC
    std::uint32_t departure_s;
    // Duración del vuelo en segundos
    std::uint32_t duration_s;
    // Distancia Haversine en km
    double distance_km;
    // Columna flight_edge_id, por ejemplo F000001
    std::string id;
    // Hace falta para escribir la solución de la parte 2
    std::string callsign;
    std::string airline_name;
};

/**
 * @brief Grafo dirigido de aeropuertos guardado con listas de adyacencia.
 *
 * Cada aeropuerto u tiene un vector con las aristas que salen de él:
 *
 * ```text
 *   routes
 *   +---+     +--------+--------+
 * 0 | . | --> | 0 -> a | 0 -> b |
 *   +---+     +--------+--------+--------+
 * 1 | . | --> | 1 -> c | 1 -> d | 1 -> e |
 *   +---+     +--------+--------+--------+
 * ```
 *
 * Tenemos dos listas de adyacencia, una para cada parte:
 * - routes, para la parte 1, con una arista por cada par origen y destino.
 * - flights, para la parte 2, con una arista por vuelo. Los vuelos de cada
 *   aeropuerto están ordenados por hora de salida para poder hacer búsqueda
 *   binaria con first_flight_at_or_after.
 *
 * Al cargar descartamos los vuelos que salen y llegan al mismo aeropuerto,
 * porque nunca forman parte de un camino óptimo.
 */
class Graph {
public:
    // Número de aeropuertos
    std::uint32_t n_vertex = 0;

    // Aeropuertos, la posición en el vector es su id interno
    std::vector<Airport> airports;

    // Tabla para pasar de código IATA a id interno. El índice lo calcula
    // iata_index. Las posiciones sin aeropuerto valen NO_AIRPORT.
    std::vector<std::uint32_t> iata_to_id = std::vector<std::uint32_t>(IATA_SLOTS, NO_AIRPORT);

    // routes[u] tiene las conexiones que salen de u, para la parte 1
    std::vector<std::vector<Route>> routes;

    // flights[u] tiene los vuelos que salen de u ordenados por hora, para la parte 2
    std::vector<std::vector<Flight>> flights;

    // Contadores para mostrar por pantalla y usar en la memoria
    std::size_t n_routes = 0;
    std::size_t n_flights = 0;
    std::uint32_t n_self_loops_discarded = 0;

    // Mayor velocidad media (km/s) de todos los vuelos. La heurística del
    // tiempo la necesita para estimar cuánto falta como mínimo.
    double max_speed_km_s = 0.0;

    /**
     * @brief Lee vertices.csv y edges.csv y construye el grafo.
     *
     * @param vertices_path Ruta de vertices.csv
     * @param edges_path Ruta de edges.csv
     * @return Grafo con las dos listas de adyacencia rellenas
     */
    static Graph build_from_files(const std::string& vertices_path,
                                  const std::string& edges_path);

    /**
     * @brief Convierte un código IATA en una posición de la tabla iata_to_id.
     *
     * Tratamos las 3 letras como un número en base 26. Por ejemplo, para MAD
     * la posición es M * 26 * 26 + A * 26 + D, con A = 0 y Z = 25.
     *
     * @param iata Código de 3 letras mayúsculas
     * @return Posición en la tabla, o -1 si el código no tiene ese formato
     */
    [[nodiscard]] static int iata_index(const std::string& iata);

    /**
     * @brief Busca el id interno de un aeropuerto a partir de su código IATA.
     *
     * @param iata Código del aeropuerto, por ejemplo MAD
     * @return El id, o std::nullopt si el aeropuerto no existe
     */
    [[nodiscard]] std::optional<std::uint32_t> find_airport(const std::string& iata) const;

    /**
     * @brief Busca el primer vuelo que sale de u a la hora indicada o después.
     *
     * Hace una búsqueda binaria sobre flights[u], que está ordenado por hora.
     * Si devuelve flights[u].size(), ese día no sale ningún vuelo más. Según
     * el enunciado los horarios se repiten cada día, así que habría que seguir
     * buscando al día siguiente.
     *
     * @param u Id del aeropuerto
     * @param time_of_day_s Hora del día en segundos
     * @return Posición del vuelo dentro de flights[u]
     */
    [[nodiscard]] std::size_t first_flight_at_or_after(std::uint32_t u,
                                                       std::uint32_t time_of_day_s) const;

    /**
     * @brief Calcula la distancia Haversine en km entre dos aeropuertos.
     *
     * Usa las coordenadas de vertices.csv y el radio EARTH_RADIUS_KM. El
     * resultado coincide con la columna haversine_km de edges.csv salvo por el
     * redondeo a 3 decimales del CSV.
     */
    [[nodiscard]] double haversine_km(std::uint32_t u, std::uint32_t v) const;
};

#endif
