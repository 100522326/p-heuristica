#ifndef ABIERTA_HPP
#define ABIERTA_HPP

#include "estado.hpp"

#include <cmath>
#include <cstddef>
#include <vector>

/**
 * @brief Lista abierta implementada con Dial's bucketing.
 *
 * Tenemos un vector de cubos. Cada cubo guarda los estados cuya prioridad, sin
 * decimales, vale lo mismo: en el cubo k están los que tienen prioridad en
 * [base + k, base + k + 1), donde base es la parte entera de la primera
 * prioridad que se inserta. En la parte 1 cada cubo abarca 1 km y en la
 * parte 2, 1 segundo.
 *
 * Un cursor apunta al primer cubo que puede tener algo. Con una heurística
 * consistente (y con h = 0) la prioridad de lo que sacamos nunca baja, así que
 * el cursor solo avanza y cada cubo vacío se salta una sola vez.
 *
 * Dial's bucketing original solo vale para prioridades enteras. Aquí los costes
 * tienen decimales (kilómetros en la parte 1 y la heurística en las dos), así
 * que dentro de un cubo puede haber prioridades distintas. Para no perder la
 * optimalidad, al sacar buscamos el menor dentro del cubo actual. Los cubos son
 * de una sola unidad, así que suelen tener muy pocos estados.
 *
 * Insertar cuesta O(1) (salvo cuando hay que crecer el vector). Sacar cuesta lo
 * que ocupe el cubo actual más los cubos vacíos que salta el cursor.
 *
 * No hay operación para bajar la prioridad de un estado que ya está dentro.
 * Si encontramos un camino mejor, volvemos a meter el estado con la nueva
 * prioridad. La copia antigua sale más tarde y la lista cerrada la descarta.
 */
class Abierta {
    /**
     * @brief Elemento de un cubo: un estado y su prioridad.
     */
    struct Nodo {
        // g(n) en Dijkstra, f(n) = g(n) + h(n) en A*
        double prioridad;
        Estado estado;
    };

    // cubos[k] tiene los estados con prioridad en [base + k, base + k + 1)
    std::vector<std::vector<Nodo>> cubos;
    // Parte entera de la primera prioridad insertada
    double base = 0.0;
    // Primer cubo que puede tener estados; los anteriores están vacíos
    std::size_t cursor = 0;
    // Número total de estados en la lista
    std::size_t total = 0;

    /**
     * @brief Calcula el cubo en el que va una prioridad.
     *
     * Si por redondeo la prioridad cae antes del cursor, la metemos en el cubo
     * del cursor. Como dentro del cubo buscamos el menor, sale igualmente la
     * primera.
     */
    [[nodiscard]] std::size_t cubo_de(double prioridad) const noexcept {
        const double desplazamiento = std::floor(prioridad) - base;
        if (desplazamiento <= static_cast<double>(cursor)) return cursor;
        return static_cast<std::size_t>(desplazamiento);
    }

public:
    /**
     * @brief Devuelve true si no queda ningún estado en la lista.
     */
    [[nodiscard]] bool is_empty() const noexcept { return total == 0; }

    /**
     * @brief Devuelve cuántos estados hay ahora en la lista.
     */
    [[nodiscard]] std::size_t size() const noexcept { return total; }

    /**
     * @brief Devuelve cuántos cubos tiene ahora el vector, vacíos incluidos.
     */
    [[nodiscard]] std::size_t num_cubos() const noexcept { return cubos.size(); }

    /**
     * @brief Inserta un estado con la prioridad indicada.
     *
     * Lo añadimos al final de su cubo. Si el cubo aún no existe, alargamos el
     * vector hasta él.
     *
     * @param estado Estado a insertar
     * @param prioridad Valor por el que se ordena, cuanto menor antes sale
     */
    void push(const Estado& estado, double prioridad) {
        // La primera inserción fija desde qué valor empiezan los cubos
        if (cubos.empty()) base = std::floor(prioridad);

        const std::size_t k = cubo_de(prioridad);
        if (k >= cubos.size()) cubos.resize(k + 1);
        cubos[k].push_back({prioridad, estado});
        ++total;
    }

    /**
     * @brief Saca y devuelve el estado con menor prioridad.
     *
     * Avanzamos el cursor hasta el primer cubo con algo, buscamos en él el de
     * menor prioridad, lo cambiamos por el último del cubo y lo quitamos.
     * No hay que llamar a esta función si la lista está vacía.
     *
     * @return Estado con menor prioridad
     */
    Estado pop() {
        while (cubos[cursor].empty()) ++cursor;
        std::vector<Nodo>& cubo = cubos[cursor];

        // Buscamos el menor dentro del cubo
        std::size_t menor = 0;
        for (std::size_t i = 1; i < cubo.size(); ++i) {
            if (cubo[i].prioridad < cubo[menor].prioridad) menor = i;
        }

        const Estado mejor = cubo[menor].estado;
        cubo[menor] = cubo.back();
        cubo.pop_back();
        --total;
        return mejor;
    }
};

#endif
