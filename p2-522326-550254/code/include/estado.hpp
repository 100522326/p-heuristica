#ifndef ESTADO_HPP
#define ESTADO_HPP

#include <cstdint>

/**
 * @brief Estado del problema de búsqueda.
 *
 * Un estado es el aeropuerto en el que estamos. En la parte 1 esto basta,
 * porque el coste solo depende de por dónde pasamos.
 *
 * En la parte 2 (la del tiempo) también importa la hora a la que hemos llegado,
 * porque de ella depende qué vuelos podemos coger después. Por eso hay un
 * segundo campo, que la parte 1 simplemente deja a 0 y no usa.
 */
struct Estado {
    // Id interno del aeropuerto, entre 0 y n_vertex - 1
    std::uint32_t aeropuerto;
    // Parte 2: segundos desde el 1 de diciembre de 2022 a las 00:00 UTC en los
    // que llegamos al aeropuerto (puede pasar de 86400 si cruzamos de día)
    std::uint32_t tiempo = 0;
};

#endif