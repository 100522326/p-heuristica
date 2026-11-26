#ifndef ABIERTA_HPP
#define ABIERTA_HPP

#include "estado.hpp"

#include <cstddef>
#include <vector>

/**
 * @brief Lista abierta implementada como un montículo binario de mínimos.
 *
 * En la práctica anterior usábamos Dial's bucketing, pero eso solo funciona con
 * prioridades enteras. Ahora los costes son kilómetros con decimales, así que
 * hemos cambiado a un montículo. Insertar y sacar cuestan O(log n).
 *
 * El montículo se guarda en un vector. Para el nodo en la posición i:
 * - su padre está en (i - 1) / 2
 * - su hijo izquierdo está en 2i + 1
 * - su hijo derecho está en 2i + 2
 *
 * La raíz, en la posición 0, siempre tiene la menor prioridad.
 *
 * No hay operación para bajar la prioridad de un estado que ya está dentro.
 * Si encontramos un camino mejor, volvemos a meter el estado con la nueva
 * prioridad. La copia antigua sale más tarde y la lista cerrada la descarta.
 */
class Abierta {
    /**
     * @brief Elemento del montículo: un estado y su prioridad.
     */
    struct Nodo {
        // g(n) en Dijkstra, f(n) = g(n) + h(n) en A*
        double prioridad;
        Estado estado;
    };

    std::vector<Nodo> monticulo;

    /**
     * @brief Intercambia los nodos de las posiciones i y j.
     */
    void intercambiar(std::size_t i, std::size_t j) noexcept {
        const Nodo tmp = monticulo[i];
        monticulo[i] = monticulo[j];
        monticulo[j] = tmp;
    }

    /**
     * @brief Sube el nodo de la posición i mientras sea menor que su padre.
     *
     * Se usa después de insertar al final del vector.
     *
     * @param i Posición del nodo que hay que colocar
     */
    void subir(std::size_t i) noexcept {
        while (i > 0) {
            const std::size_t padre = (i - 1) / 2;
            // Si el padre ya es menor o igual, el nodo está en su sitio
            if (monticulo[padre].prioridad <= monticulo[i].prioridad) break;
            intercambiar(i, padre);
            i = padre;
        }
    }

    /**
     * @brief Baja el nodo de la posición i mientras alguno de sus hijos sea menor.
     *
     * Se usa después de sacar la raíz, cuando ponemos el último nodo arriba.
     *
     * @param i Posición del nodo que hay que colocar
     */
    void bajar(std::size_t i) noexcept {
        const std::size_t n = monticulo.size();
        while (true) {
            const std::size_t izq = 2 * i + 1;
            const std::size_t der = 2 * i + 2;
            std::size_t menor = i;

            // Buscamos el menor entre el nodo y sus dos hijos
            if (izq < n && monticulo[izq].prioridad < monticulo[menor].prioridad) menor = izq;
            if (der < n && monticulo[der].prioridad < monticulo[menor].prioridad) menor = der;

            // Si el menor es el propio nodo, ya hemos terminado
            if (menor == i) break;

            intercambiar(i, menor);
            i = menor;
        }
    }

public:
    /**
     * @brief Devuelve true si no queda ningún estado en la lista.
     */
    [[nodiscard]] bool is_empty() const noexcept { return monticulo.empty(); }

    /**
     * @brief Inserta un estado con la prioridad indicada.
     *
     * Lo añadimos al final del vector y lo subimos hasta su posición.
     *
     * @param estado Estado a insertar
     * @param prioridad Valor por el que se ordena, cuanto menor antes sale
     */
    void push(const Estado& estado, double prioridad) {
        monticulo.push_back({prioridad, estado});
        subir(monticulo.size() - 1);
    }

    /**
     * @brief Saca y devuelve el estado con menor prioridad.
     *
     * Guardamos la raíz, ponemos el último nodo en su lugar y lo bajamos.
     * No hay que llamar a esta función si la lista está vacía.
     *
     * @return Estado con menor prioridad
     */
    Estado pop() {
        const Estado mejor = monticulo[0].estado;
        monticulo[0] = monticulo.back();
        monticulo.pop_back();
        if (!monticulo.empty()) bajar(0);
        return mejor;
    }
};

#endif
