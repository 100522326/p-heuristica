#include "../include/graph.hpp"

#include <charconv>
#include <cmath>
#include <fstream>
#include <stdexcept>
#include <string_view>

/**
 * @brief Funciones auxiliares para leer los CSV y montar el grafo.
 *
 * Están en un namespace anónimo porque solo se usan en este fichero.
 */
namespace {

/**
 * @brief Separa una línea del CSV en sus campos.
 *
 * No basta con cortar por comas, porque algunos nombres de vertices.csv van
 * entre comillas y tienen comas dentro, por ejemplo "Sandefjord Airport, Torp".
 * Dentro de las comillas, dos comillas seguidas representan una comilla.
 *
 * @param line Línea leída del fichero
 * @return Vector con el texto de cada campo
 */
std::vector<std::string> split_csv_line(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    bool in_quotes = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (in_quotes) {
            if (c == '"') {
                // "" dentro de comillas es una comilla literal
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    current.push_back('"');
                    ++i;
                } else {
                    in_quotes = false;
                }
            } else {
                current.push_back(c);
            }
        } else if (c == '"') {
            in_quotes = true;
        } else if (c == ',') {
            // Fin del campo actual
            fields.push_back(std::move(current));
            current.clear();
        } else if (c != '\r') {
            // Ignoramos el \r por si el fichero tiene saltos de línea de Windows
            current.push_back(c);
        }
    }
    fields.push_back(std::move(current));
    return fields;
}

/**
 * @brief Cabecera de un CSV, para buscar columnas por su nombre.
 *
 * Así no dependemos del orden de las columnas en el fichero.
 */
class CsvHeader {
    std::vector<std::string> columns_;

public:
    /**
     * @param header Campos de la primera línea del CSV
     */
    explicit CsvHeader(std::vector<std::string> header) : columns_(std::move(header)) {}

    /**
     * @brief Devuelve la posición de una columna.
     *
     * Recorre la cabecera de una en una. Hay menos de 30 columnas y solo
     * buscamos cada una una vez, así que no hace falta nada más rápido.
     *
     * Lanza una excepción si la columna no existe.
     */
    [[nodiscard]] std::size_t at(const std::string& column) const {
        for (std::size_t i = 0; i < columns_.size(); ++i) {
            if (columns_[i] == column) return i;
        }
        throw std::runtime_error("Columna no encontrada en CSV: " + column);
    }
};

/**
 * @brief Ordena los vuelos de un aeropuerto por hora de salida.
 *
 * Es una ordenación por inserción. Cuesta O(n^2), pero el aeropuerto con más
 * vuelos tiene 578 y solo ordenamos una vez al cargar.
 *
 * @param out Vuelos que salen de un aeropuerto
 */
void sort_by_departure(std::vector<Flight>& out) {
    for (std::size_t i = 1; i < out.size(); ++i) {
        Flight actual = std::move(out[i]);
        std::size_t j = i;
        // Desplazamos a la derecha los vuelos que salen más tarde que el actual
        while (j > 0 && out[j - 1].departure_s > actual.departure_s) {
            out[j] = std::move(out[j - 1]);
            --j;
        }
        out[j] = std::move(actual);
    }
}

/**
 * @brief Convierte un texto en un número.
 *
 * Usamos std::from_chars porque es más rápido que std::istringstream y no
 * depende del idioma del sistema.
 *
 * @tparam T Tipo del número, por ejemplo double o std::uint32_t
 * @param s Texto con el número
 * @param what Nombre del campo, solo para el mensaje de error
 */
template <typename T>
T parse_number(std::string_view s, std::string_view what) {
    T value{};
    auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), value);
    if (ec != std::errc{}) {
        throw std::runtime_error("Valor numérico inválido en " + std::string(what) + ": '" + std::string(s) + "'");
    }
    return value;
}

/**
 * @brief Convierte una fecha del CSV en segundos desde el 1 de diciembre a las 00:00.
 *
 * El formato es siempre YYYY-MM-DDTHH:MM:SSZ, por ejemplo 2022-12-01T08:13:05Z.
 * Todos los datos son de diciembre de 2022, así que solo necesitamos el día.
 *
 * @param ts Fecha en formato ISO 8601
 * @return Segundos desde 2022-12-01T00:00:00Z
 */
std::uint32_t parse_timestamp_s(std::string_view ts) {
    if (ts.size() < 19 || ts[10] != 'T') {
        throw std::runtime_error("Timestamp inválido: " + std::string(ts));
    }
    const auto day = parse_number<std::uint32_t>(ts.substr(8, 2), "día");
    const auto h = parse_number<std::uint32_t>(ts.substr(11, 2), "hora");
    const auto m = parse_number<std::uint32_t>(ts.substr(14, 2), "minuto");
    const auto s = parse_number<std::uint32_t>(ts.substr(17, 2), "segundo");
    return (day - 1) * SECONDS_PER_DAY + h * 3600 + m * 60 + s;
}

/**
 * @brief Lee vertices.csv y rellena airports e iata_to_id.
 *
 * Cada aeropuerto recibe como id su posición en el vector airports.
 */
void load_airports(const std::string& path, Graph& g) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Error al abrir el fichero: " + path);

    // La primera línea es la cabecera
    std::string line;
    if (!std::getline(in, line)) throw std::runtime_error("Fichero vacío: " + path);
    const CsvHeader header(split_csv_line(line));
    const std::size_t c_iata = header.at("acronym");
    const std::size_t c_lon = header.at("longitude_deg");
    const std::size_t c_lat = header.at("latitude_deg");
    const std::size_t c_name = header.at("airport_name");
    const std::size_t c_city = header.at("city");
    const std::size_t c_country = header.at("country");

    while (std::getline(in, line)) {
        if (line.empty()) continue;
        auto f = split_csv_line(line);

        Airport a;
        a.iata = std::move(f[c_iata]);
        a.lon = parse_number<double>(f[c_lon], "longitude_deg");
        a.lat = parse_number<double>(f[c_lat], "latitude_deg");
        a.name = std::move(f[c_name]);
        a.city = std::move(f[c_city]);
        a.country = std::move(f[c_country]);

        // Guardamos el id en la tabla de códigos IATA
        const int slot = Graph::iata_index(a.iata);
        if (slot < 0) throw std::runtime_error("Código IATA inválido en vertices.csv: " + a.iata);
        if (g.iata_to_id[slot] != NO_AIRPORT) {
            throw std::runtime_error("Código IATA duplicado en vertices.csv: " + a.iata);
        }
        g.iata_to_id[slot] = static_cast<std::uint32_t>(g.airports.size());
        g.airports.push_back(std::move(a));
    }
    g.n_vertex = static_cast<std::uint32_t>(g.airports.size());
}

/**
 * @brief Lee edges.csv y mete cada vuelo en la lista de adyacencia flights.
 *
 * Hay que llamarla después de load_airports, porque necesita traducir los
 * códigos IATA a ids. Al terminar ordena los vuelos de cada aeropuerto por
 * hora de salida.
 */
void load_flights(const std::string& path, Graph& g) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Error al abrir el fichero: " + path);

    std::string line;
    if (!std::getline(in, line)) throw std::runtime_error("Fichero vacío: " + path);
    const CsvHeader header(split_csv_line(line));
    const std::size_t c_origin = header.at("origin");
    const std::size_t c_dest = header.at("destination");
    const std::size_t c_id = header.at("flight_edge_id");
    const std::size_t c_dep = header.at("departure_time_utc");
    const std::size_t c_arr = header.at("arrival_time_utc");
    const std::size_t c_km = header.at("haversine_km");
    const std::size_t c_airline = header.at("airline_name");
    const std::size_t c_callsign = header.at("callsign");

    // Una lista vacía por aeropuerto
    g.flights.assign(g.n_vertex, {});

    while (std::getline(in, line)) {
        if (line.empty()) continue;
        auto f = split_csv_line(line);

        const auto from = g.find_airport(f[c_origin]);
        const auto to = g.find_airport(f[c_dest]);
        if (!from || !to) {
            throw std::runtime_error("Vuelo " + f[c_id] + " con aeropuerto desconocido");
        }

        // Un vuelo que vuelve al mismo aeropuerto no sirve para ir a ningún sitio
        if (*from == *to) {
            ++g.n_self_loops_discarded;
            continue;
        }

        const std::uint32_t dep = parse_timestamp_s(f[c_dep]);
        const std::uint32_t arr = parse_timestamp_s(f[c_arr]);
        if (arr < dep) throw std::runtime_error("Vuelo " + f[c_id] + " llega antes de salir");

        Flight flight;
        flight.to = *to;
        flight.departure_s = dep;
        flight.duration_s = arr - dep;
        flight.distance_km = parse_number<double>(f[c_km], "haversine_km");
        flight.id = std::move(f[c_id]);
        flight.callsign = std::move(f[c_callsign]);
        flight.airline_name = std::move(f[c_airline]);

        // Nos quedamos con la velocidad más alta, la usa heuristic_p2
        if (flight.duration_s > 0) {
            const double speed = flight.distance_km / flight.duration_s;
            if (speed > g.max_speed_km_s) g.max_speed_km_s = speed;
        }

        g.flights[*from].push_back(std::move(flight));
        ++g.n_flights;
    }

    for (auto& out : g.flights) {
        sort_by_departure(out);
    }
}

/**
 * @brief Construye la lista de adyacencia de la parte 1 a partir de los vuelos.
 *
 * Para cada aeropuerto recorre sus vuelos y añade una conexión por cada
 * destino distinto. Los vuelos repetidos al mismo destino se saltan, porque
 * todos tienen la misma distancia.
 */
void build_routes(Graph& g) {
    g.routes.assign(g.n_vertex, {});

    for (std::uint32_t u = 0; u < g.n_vertex; ++u) {
        // added[v] es true si ya hemos añadido la conexión u -> v
        std::vector<bool> added(g.n_vertex, false);

        for (const Flight& f : g.flights[u]) {
            if (added[f.to]) continue;
            added[f.to] = true;
            g.routes[u].push_back({f.to, f.distance_km});
            ++g.n_routes;
        }
    }
}

} // namespace

// Documentación en graph.hpp
Graph Graph::build_from_files(const std::string& vertices_path, const std::string& edges_path) {
    Graph g;
    // El orden importa, porque los vuelos necesitan los aeropuertos ya cargados
    load_airports(vertices_path, g);
    load_flights(edges_path, g);
    build_routes(g);
    return g;
}

// Documentación en graph.hpp
int Graph::iata_index(const std::string& iata) {
    if (iata.size() != 3) return -1;
    int index = 0;
    for (const char c : iata) {
        if (c < 'A' || c > 'Z') return -1;
        // Cada letra es una cifra en base 26
        index = index * 26 + (c - 'A');
    }
    return index;
}

// Documentación en graph.hpp
std::optional<std::uint32_t> Graph::find_airport(const std::string& iata) const {
    const int slot = iata_index(iata);
    if (slot < 0 || iata_to_id[slot] == NO_AIRPORT) return std::nullopt;
    return iata_to_id[slot];
}

// Documentación en graph.hpp
std::size_t Graph::first_flight_at_or_after(std::uint32_t u, std::uint32_t time_of_day_s) const {
    const auto& out = flights[u];
    // Buscamos en el intervalo [low, high). Al final low es la primera
    // posición con departure_s >= time_of_day_s.
    std::size_t low = 0;
    std::size_t high = out.size();
    while (low < high) {
        // Así evitamos el desbordamiento de (low + high) / 2
        const std::size_t mid = low + (high - low) / 2;
        if (out[mid].departure_s < time_of_day_s) {
            low = mid + 1;
        } else {
            high = mid;
        }
    }
    return low;
}

// Documentación en graph.hpp
double Graph::haversine_km(std::uint32_t u, std::uint32_t v) const {
    constexpr double deg_to_rad = 3.14159265358979323846 / 180.0;
    const Airport& a = airports[u];
    const Airport& b = airports[v];

    // Las funciones trigonométricas trabajan en radianes
    const double lat1 = a.lat * deg_to_rad;
    const double lat2 = b.lat * deg_to_rad;
    const double dlat = lat2 - lat1;
    const double dlon = (b.lon - a.lon) * deg_to_rad;

    const double s = std::sin(dlat / 2) * std::sin(dlat / 2) +
                     std::cos(lat1) * std::cos(lat2) * std::sin(dlon / 2) * std::sin(dlon / 2);

    // Por errores de redondeo s puede pasar un poco de 1 y asin daría NaN
    return 2.0 * EARTH_RADIUS_KM * std::asin(std::sqrt(s > 1.0 ? 1.0 : s));
}

