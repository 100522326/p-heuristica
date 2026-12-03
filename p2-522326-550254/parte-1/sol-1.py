#!/usr/bin/env python3
"""Parte 1: minimiza la distancia recorrida con fuerza bruta (búsqueda no informada).

Uso: ./sol-1.py <fichero-entrada> <fichero-salida>

Este script no resuelve nada por sí mismo, solo prepara las rutas y lanza el
ejecutable de C++ (app, en la carpeta de la práctica) en el modo "fuerza-bruta". El ejecutable es el que lee el
fichero de entrada, busca la solución, la muestra por pantalla y la escribe en
el fichero de salida.
"""

import os
import subprocess
import sys

# Modo con el que se lanza el ejecutable
MODO = "fuerza-bruta"

# Los dos ficheros de datos que necesita el ejecutable
CSVS = ("vertices.csv", "edges.csv")


def resolver_ruta(ruta, carpeta_script):
    """Devuelve la ruta absoluta de un fichero.

    Si la ruta no lleva ninguna carpeta (solo el nombre), se asume la carpeta
    del script, como pide el enunciado. Si lleva carpeta, absoluta o relativa,
    se respeta tal cual.
    """
    if os.path.dirname(ruta) == "":
        return os.path.join(carpeta_script, ruta)
    return os.path.abspath(ruta)


def buscar_datos(carpeta_script):
    """Busca la carpeta donde están vertices.csv y edges.csv.

    Primero mira donde se ejecuta el script (lo que dice el enunciado), luego
    junto al script y por último en ../data, que es donde están en el repo.
    """
    candidatas = [
        os.getcwd(),
        carpeta_script,
        os.path.join(carpeta_script, "..", "data"),
    ]
    for carpeta in candidatas:
        if all(os.path.isfile(os.path.join(carpeta, csv)) for csv in CSVS):
            return os.path.abspath(carpeta)
    return None


def buscar_ejecutable(carpeta_script):
    """Devuelve la ruta del ejecutable app, compilándolo con make si aún no existe.

    El Makefile está en la carpeta de la práctica (la que contiene parte-1,
    parte-2 y parte-3) y deja app en esa misma carpeta.
    """
    carpeta_raiz = os.path.abspath(os.path.join(carpeta_script, ".."))
    ejecutable = os.path.join(carpeta_raiz, "app")
    if not os.path.isfile(ejecutable):
        print("Compilando el ejecutable con make...", file=sys.stderr)
        subprocess.run(["make", "-C", carpeta_raiz], check=True, stdout=sys.stderr)
    return ejecutable


def main():
    if len(sys.argv) != 3:
        print(f"Uso: {sys.argv[0]} <fichero-entrada> <fichero-salida>", file=sys.stderr)
        return 1

    carpeta_script = os.path.dirname(os.path.abspath(__file__))
    entrada = resolver_ruta(sys.argv[1], carpeta_script)
    salida = resolver_ruta(sys.argv[2], carpeta_script)

    # Si el fichero de entrada no está junto al script pero sí donde estamos
    # ejecutando, usamos ese para no fallar por una tontería
    if not os.path.isfile(entrada) and os.path.dirname(sys.argv[1]) == "":
        en_cwd = os.path.abspath(sys.argv[1])
        if os.path.isfile(en_cwd):
            entrada = en_cwd

    if not os.path.isfile(entrada):
        print(f"Error: no existe el fichero de entrada {entrada}", file=sys.stderr)
        return 1

    datos = buscar_datos(carpeta_script)
    if datos is None:
        print("Error: no se encuentran vertices.csv y edges.csv", file=sys.stderr)
        return 1

    ejecutable = buscar_ejecutable(carpeta_script)

    # El ejecutable lee los CSV de su directorio de trabajo, así que lo
    # lanzamos desde la carpeta de datos. Las rutas de entrada y salida ya son
    # absolutas, por eso no se rompen al cambiar de carpeta.
    resultado = subprocess.run([ejecutable, MODO, entrada, salida], cwd=datos)
    return resultado.returncode


if __name__ == "__main__":
    sys.exit(main())
