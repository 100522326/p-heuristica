# Compila todo el código C++ de la práctica (code/src y code/include) en un
# único ejecutable llamado app. Las tres partes usan el mismo ejecutable: cada
# script sol-N.py lo lanza con un modo distinto.
#
# Como pide el enunciado, app se genera en la carpeta desde la que se invoca
# make. Las rutas de los fuentes se calculan a partir de donde está este
# Makefile, así que funciona aunque se llame desde otra carpeta.
#
# Uso:
#   make         compila app
#   make clean   borra app

# Carpeta donde está este Makefile
RAIZ := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))

CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -Wpedantic

SRC = $(wildcard $(RAIZ)code/src/*.cpp)
HDR = $(wildcard $(RAIZ)code/include/*.hpp)
BIN = app

$(BIN): $(SRC) $(HDR)
	$(CXX) $(CXXFLAGS) $(SRC) -o $@

clean:
	rm -f $(BIN)

.PHONY: clean
