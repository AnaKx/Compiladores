# ============================================================================
# Makefile
# Construcción del proyecto (no es una fase)
#
# Qué hace:
#   Da las instrucciones para `make`: correr ANTLR sobre la gramática, compilar
#   ./compilador y los tres programas de prueba, y correr las pruebas.
#
# Papel en el proceso:
#   Es lo primero que se usa: convierte todos los archivos en programas.
#   Comandos: make | make test | make cuadruplos | make clean
#   Requiere: brew install antlr antlr4-cpp-runtime
# ============================================================================

LEXSIN := 1_lexico_sintaxis
SEM := 2_semantica
COD := 3_codigo_intermedio
VM := 4_maquina_virtual
EST := estructuras
GEN := $(LEXSIN)/generated

# Con -I de cada carpeta, los #include "archivo.hpp" funcionan sin escribir la carpeta
INCLUDES := -I$(LEXSIN) -I$(SEM) -I$(COD) -I$(VM) -I$(EST)

BREW := $(shell brew --prefix)
CXX := clang++
CXXFLAGS := -std=c++17 -Wall -I$(BREW)/include/antlr4-runtime -I$(GEN) $(INCLUDES)
LDFLAGS := -L$(BREW)/lib -lantlr4-runtime -Wl,-rpath,$(BREW)/lib

GENERADOS := $(GEN)/BabyDuckLexer.cpp $(GEN)/BabyDuckParser.cpp \
             $(GEN)/BabyDuckListener.cpp $(GEN)/BabyDuckBaseListener.cpp
FUENTES := main.cpp $(GENERADOS)

ESTRUCTURAS := $(EST)/stack.hpp $(EST)/queue.hpp $(EST)/hash.hpp
LEXICO := $(LEXSIN)/reporte_errores.hpp
SEMANTICO := $(SEM)/cubo_semantico.hpp $(SEM)/tablas.hpp $(SEM)/semantica.hpp
CODIGO := $(COD)/memoria.hpp $(COD)/cuadruplos.hpp $(COD)/generador.hpp
MAQUINA := $(VM)/programa_objeto.hpp $(VM)/memoria_ejecucion.hpp $(VM)/maquina_virtual.hpp

compilador: $(FUENTES) $(LEXICO) $(SEMANTICO) $(CODIGO) $(MAQUINA) $(ESTRUCTURAS)
	$(CXX) $(CXXFLAGS) $(FUENTES) -o $@ $(LDFLAGS)

# ANTLR lee la gramatica y genera el codigo C++ del scanner, del parser y del listener
$(GENERADOS): $(LEXSIN)/BabyDuck.g4
	antlr -Dlanguage=Cpp -listener -o $(GEN) -Xexact-output-dir $(LEXSIN)/BabyDuck.g4

# Cada prueba unitaria se compila en la carpeta unitarias/ de su fase
TEST_TABLAS := pruebas/$(SEM)/unitarias/test_tablas
TEST_CUADRUPLOS := pruebas/$(COD)/unitarias/test_cuadruplos
TEST_MAQUINA := pruebas/$(VM)/unitarias/test_maquina

test: compilador $(TEST_TABLAS) $(TEST_CUADRUPLOS) $(TEST_MAQUINA)
	./pruebas/correr_pruebas.sh
	./$(TEST_TABLAS)
	./$(TEST_CUADRUPLOS)
	./$(TEST_MAQUINA)

# Despliega la fila de cuadruplos de los programas de prueba
cuadruplos: compilador
	./pruebas/$(COD)/mostrar_cuadruplos.sh

# Pruebas del directorio de funciones y tablas de variables (sin ANTLR)
test_tablas: $(TEST_TABLAS)
$(TEST_TABLAS): $(TEST_TABLAS).cpp $(SEM)/tablas.hpp $(SEM)/cubo_semantico.hpp $(COD)/memoria.hpp $(EST)/hash.hpp
	$(CXX) -std=c++17 -Wall $(INCLUDES) $@.cpp -o $@

# Pruebas de las pilas y la fila de cuadruplos (sin ANTLR)
test_cuadruplos: $(TEST_CUADRUPLOS)
$(TEST_CUADRUPLOS): $(TEST_CUADRUPLOS).cpp $(COD)/cuadruplos.hpp $(COD)/memoria.hpp $(SEM)/cubo_semantico.hpp $(ESTRUCTURAS)
	$(CXX) -std=c++17 -Wall $(INCLUDES) $@.cpp -o $@

# Pruebas de la memoria de ejecucion y la maquina virtual (sin ANTLR)
test_maquina: $(TEST_MAQUINA)
$(TEST_MAQUINA): $(TEST_MAQUINA).cpp $(MAQUINA) $(CODIGO) $(SEMANTICO) $(ESTRUCTURAS)
	$(CXX) -std=c++17 -Wall $(INCLUDES) $@.cpp -o $@

clean:
	rm -rf $(GEN) compilador $(TEST_TABLAS) $(TEST_CUADRUPLOS) $(TEST_MAQUINA)

.PHONY: test clean cuadruplos test_tablas test_cuadruplos test_maquina
