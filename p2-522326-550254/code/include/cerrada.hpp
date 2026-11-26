#ifndef CERRADA_HPP
#define CERRADA_HPP

#include "estado.hpp"

#include <cstdint>
#include <vector>

/**
 * @brief Lista cerrada con los estados que ya hemos expandido.
 *
 * Cada aeropuerto tiene un id entre 0 y n - 1, así que usamos un vector con una
 * marca por aeropuerto. El índice del vector es el id del aeropuerto. Consultar
 * y marcar cuestan O(1) y no hace falta ninguna tabla hash.
 *
 * Usamos uint8_t en vez de bool porque std::vector<bool> guarda los valores
 * como bits y cada acceso es más lento.
 */
class Cerrada {
    // 0 = no expandido, 1 = expandido
    std::vector<std::uint8_t> cerrados;

public:
    /**
     * @brief Crea la lista con todos los aeropuertos sin expandir.
     *
     * @param n Número de aeropuertos del grafo
     */
    explicit Cerrada(std::uint32_t n) : cerrados(n, 0) {}

    /**
     * @brief Devuelve true si el estado ya está en la lista cerrada.
     */
    [[nodiscard]] bool contains(const Estado& estado) const noexcept {
        return cerrados[estado.aeropuerto] != 0;
    }

    /**
     * @brief Intenta meter un estado en la lista cerrada.
     *
     * Si el estado ya estaba cerrado devuelve false y no cambia nada. Si no,
     * lo marca y devuelve true.
     */
    bool try_close(const Estado& estado) noexcept {
        if (cerrados[estado.aeropuerto]) return false;
        cerrados[estado.aeropuerto] = 1;
        return true;
    }
};

#endif
