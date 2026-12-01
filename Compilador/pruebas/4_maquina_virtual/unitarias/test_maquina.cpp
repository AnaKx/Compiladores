// ============================================================================
// test_maquina.cpp
// Pruebas de la fase 5 (no es parte del compilador)
//
//   texto ─► scanner ─► parser ─► semántica ─► cuádruplos ─► objeto ─► MÁQUINA VIRTUAL
//
// Qué hace:
//   Prueba memoria_ejecucion.hpp y maquina_virtual.hpp directamente, sin ANTLR:
//   - la traducción dirección virtual -> segmento/tipo/casilla;
//   - que cada marco (ERA/GOSUB) tenga sus propias locales y temporales;
//   - un programa objeto armado a mano: una función doble(n) que regresa n * 2.
//
// Papel en el proceso:
//   Verifica la máquina virtual por separado del resto. Se compila con
//   `make test_maquina` y corre con `make test`. Si termina, todas pasaron.
// ============================================================================

#include <cassert>
#include <iostream>
#include <sstream>
#include <string>

#include "maquina_virtual.hpp"
#include "memoria_ejecucion.hpp"

// Regresa true si la accion lanza ErrorEjecucion
template <typename F>
bool lanzaErrorEjecucion(F accion) {
    try {
        accion();
    } catch (const ErrorEjecucion& e) {
        std::cout << "  esperado -> " << e.what() << "\n";
        return true;
    }
    return false;
}

// Objeto con: global int 1000, global float 2000, constantes 8000 = 2, 9000 = 0.5,
// letrero 10000 = "hola", y una funcion doble(n : int) con 1 local int y 1 temporal int
ProgramaObjeto objetoBase() {
    ProgramaObjeto obj;
    obj.globales = Recursos{2, 1, 0}; // x (1000), regreso de doble (1001), y (2000)
    obj.temporalesMain = Recursos{1, 0, 1};
    obj.constantes = {{8000, "2"}, {9000, "0.5"}, {10000, "\"hola\""}};
    obj.variablesGlobales = {{1000, "x"}, {1001, "regreso de doble"}, {2000, "y"}};
    InfoFuncion doble{"doble", 1, Recursos{1, 0, 0}, Recursos{1, 0, 0}, false, 1001, {{3000, "n"}}};
    obj.funciones.push_back(doble);
    return obj;
}

void pruebaDirecciones() {
    std::cout << "Direcciones -> casillas\n";
    ProgramaObjeto obj = objetoBase();
    MemoriaEjecucion mem(obj);

    // constantes ya cargadas
    assert(mem.leerInt(8000) == 2);
    assert(mem.leerNumero(9000) == 0.5);
    assert(mem.leerLetrero(10000) == "hola");
    assert(mem.leerNumero(8000) == 2.0); // int leido como numero

    // global y temporal de main
    mem.escribirInt(1000, 7);
    mem.escribirFloat(2000, 1.25);
    mem.escribirBool(7000, true);
    assert(mem.leerInt(1000) == 7);
    assert(mem.leerNumero(2000) == 1.25);
    assert(mem.leerBool(7000));

    // '=' de int a float convierte
    mem.copiar(1000, 2000);
    assert(mem.leerNumero(2000) == 7.0);

    // errores: sin valor, fuera de lo reservado, tipo sin segmento
    assert(lanzaErrorEjecucion([&] { mem.leerInt(1001); }));
    assert(lanzaErrorEjecucion([&] { mem.escribirInt(1005, 1); }));
    assert(lanzaErrorEjecucion([&] { mem.escribirInt(3000, 1); })); // main no tiene locales
    assert(lanzaErrorEjecucion([&] { mem.leerInt(500); }));
}

void pruebaMarcos() {
    std::cout << "Marcos de activación\n";
    ProgramaObjeto obj = objetoBase();
    MemoriaEjecucion mem(obj);
    mem.escribirInt(5000, 40); // temporal de main

    // ERA + PARAM + GOSUB: n = 8000 (2) en el marco nuevo
    mem.prepararMarco(0);
    mem.pasarParametro(8000, 3000);
    mem.activarMarco(0, 99);
    assert(mem.profundidad() == 2);
    assert(mem.leerInt(3000) == 2);
    // el temporal 5000 de este marco es otro que el de main
    assert(lanzaErrorEjecucion([&] { mem.leerInt(5000); }));
    mem.escribirInt(5000, 1);

    // llamada recursiva: mismas direcciones, otras casillas
    mem.prepararMarco(0);
    mem.pasarParametro(3000, 3000); // n del marco actual -> n del nuevo
    mem.activarMarco(0, 50);
    assert(mem.leerInt(3000) == 2);
    mem.escribirInt(3000, 5);
    assert(mem.liberarMarco() == 50);
    assert(mem.leerInt(3000) == 2); // el n del marco anterior no cambio
    assert(mem.leerInt(5000) == 1);

    assert(mem.liberarMarco() == 99);
    assert(mem.leerInt(5000) == 40); // de vuelta en main
    assert(lanzaErrorEjecucion([&] { mem.liberarMarco(); })); // no se puede sacar main
    assert(lanzaErrorEjecucion([&] { mem.activarMarco(0, 0); })); // GOSUB sin ERA
}

void pruebaPrograma() {
    std::cout << "Programa objeto a mano\n";
    ProgramaObjeto obj = objetoBase();
    using C = CodigoOp;
    obj.instrucciones = {
        {C::GOTO, NADA, NADA, 4},        // 0
        {C::MULT, 3000, 8000, 5000},     // 1  doble: t = n * 2
        {C::RETURN, 5000, NADA, 1001},   // 2  regresa t
        {C::ENDFUNC},                    // 3
        {C::READ, NADA, NADA, 1000},     // 4  main: read(x)
        {C::ERA, 0},                     // 5
        {C::PARAM, 1000, NADA, 3000},    // 6
        {C::GOSUB, 0, NADA, 1},          // 7
        {C::ASIGNA, 1001, NADA, 5000},   // 8  t = doble(x)
        {C::MULT, 5000, 9000, 2000},     // 9  y = t * 0.5
        {C::PRINT, NADA, NADA, 10000},   // 10
        {C::PRINT, NADA, NADA, 5000},    // 11
        {C::PRINT, NADA, NADA, 2000},    // 12
        {C::PRINTLN},                    // 13
        {C::END},                        // 14
    };
    std::istringstream entrada("21");
    std::ostringstream salida;
    MaquinaVirtual(obj, entrada, salida).ejecutar();
    std::cout << "  salida -> " << salida.str();
    assert(salida.str() == "hola 42 21.0\n");

    // sin entrada: error de ejecucion en el read
    std::istringstream vacia("");
    std::ostringstream otra;
    assert(lanzaErrorEjecucion([&] { MaquinaVirtual(obj, vacia, otra).ejecutar(); }));
}

int main() {
    pruebaDirecciones();
    pruebaMarcos();
    pruebaPrograma();
    std::cout << "\nTodas las pruebas de la máquina virtual pasaron.\n";
}
