#ifndef ESTADO_HPP
#define ESTADO_HPP

#include <cstdint>

/**
 * @brief Estado del problema de búsqueda.
 *
 * Por ahora un estado es solo el aeropuerto en el que estamos. En la parte 1
 * esto basta, porque el coste solo depende de por dónde pasamos.
 *
 * En la parte 2 habrá que añadir más información, por ejemplo la hora a la que
 * llegamos al aeropuerto.
 */
struct Estado {
    // Id interno del aeropuerto, entre 0 y n_vertex - 1
    std::uint32_t aeropuerto;
};

#endif
