// ============================================================================
// maquina_virtual.hpp
// Fase 5: máquina virtual
//
//   texto ─► scanner ─► parser ─► semántica ─► cuádruplos ─► objeto ─► MÁQUINA VIRTUAL
//
// Qué hace:
//   Ejecuta el programa objeto: un ciclo que lee el cuádruplo al que apunta el
//   instruction pointer (ip), lo interpreta según su código de operación y
//   mueve el ip (al siguiente, o al destino de un salto) hasta llegar a END.
//   Toda lectura/escritura de datos pasa por MemoriaEjecucion.
//
//   Errores de ejecución que detecta: división entre cero, desbordamiento de
//   int, variable usada sin valor, entrada inválida en read, función con tipo
//   que termina sin ejecutar return y recursión sin fin (desbordamiento de pila).
//
// Papel en el proceso:
//   Es la última fase. main.cpp la corre con --ejecutar después de compilar.
//   Recibe: el ProgramaObjeto, la entrada (read) y la salida (print).
//   Entrega: lo que imprime el programa, o un ErrorEjecucion con el cuádruplo.
//   Usa: memoria_ejecucion.hpp, programa_objeto.hpp.
// ============================================================================

#pragma once

#include <cmath>
#include <cstddef>
#include <istream>
#include <ostream>
#include <sstream>
#include <string>

#include "memoria_ejecucion.hpp"
#include "programa_objeto.hpp"

class MaquinaVirtual {
public:
    MaquinaVirtual(const ProgramaObjeto& obj, std::istream& entrada, std::ostream& salida)
        : obj(obj), mem(obj), entrada(entrada), salida(salida) {}

    // Corre hasta END. Si hay un error, lanza ErrorEjecucion con el numero de cuadruplo
    void ejecutar() {
        ip = 0;
        try {
            while (true) {
                if (ip >= obj.instrucciones.size()) throw ErrorEjecucion("el programa no terminó con END");
                const Instruccion& ins = obj.instrucciones[ip];
                if (ins.op == CodigoOp::END) break;
                paso(ins);
            }
        } catch (const ErrorEjecucion& e) {
            salida.flush();
            throw ErrorEjecucion("[cuádruplo " + std::to_string(ip) + "]: " + e.what());
        }
        if (!inicioDeLinea) salida << "\n";
        salida.flush();
    }

private:
    // Interpreta un cuadruplo y deja ip en el siguiente a ejecutar
    void paso(const Instruccion& q) {
        std::size_t siguiente = ip + 1;
        switch (q.op) {
            case CodigoOp::SUMA:
            case CodigoOp::RESTA:
            case CodigoOp::MULT:
            case CodigoOp::DIV: aritmetica(q); break;
            case CodigoOp::MAYOR:
            case CodigoOp::MENOR: relacional(q); break;
            case CodigoOp::ASIGNA: mem.copiar(q.izq, q.res); break;
            case CodigoOp::NEG:
                if (memoria::tipoDe(q.res) == Tipo::INT) {
                    mem.escribirInt(q.res, entero(-static_cast<long long>(mem.leerInt(q.izq))));
                } else {
                    mem.escribirFloat(q.res, -mem.leerNumero(q.izq));
                }
                break;

            case CodigoOp::READ: leer(q.res); break;
            case CodigoOp::PRINT:
                if (!inicioDeLinea) salida << " ";
                salida << texto(q.res);
                inicioDeLinea = false;
                break;
            case CodigoOp::PRINTLN:
                salida << "\n";
                inicioDeLinea = true;
                break;

            case CodigoOp::GOTO: siguiente = destino(q.res); break;
            case CodigoOp::GOTOF:
                if (!mem.leerBool(q.izq)) siguiente = destino(q.res);
                break;

            case CodigoOp::ERA: mem.prepararMarco(q.izq); break;
            case CodigoOp::PARAM: mem.pasarParametro(q.izq, q.res); break;
            case CodigoOp::GOSUB:
                mem.activarMarco(q.izq, ip + 1);
                siguiente = destino(q.res);
                break;
            case CodigoOp::RETURN:
                mem.copiar(q.izq, q.res); // al global de regreso de la funcion
                siguiente = mem.liberarMarco();
                break;
            case CodigoOp::ENDFUNC: {
                int actual = mem.actual().funcion;
                if (actual < 0) throw ErrorEjecucion("ENDFUNC fuera de una función");
                const InfoFuncion& f = obj.funciones[actual];
                if (!f.esVoid) {
                    throw ErrorEjecucion("la función '" + f.nombre + "' terminó sin ejecutar return");
                }
                siguiente = mem.liberarMarco();
                break;
            }
            case CodigoOp::END: break;
        }
        ip = siguiente;
    }

    void aritmetica(const Instruccion& q) {
        if (memoria::tipoDe(q.res) == Tipo::INT) { // int op int
            long long a = mem.leerInt(q.izq), b = mem.leerInt(q.der);
            long long r = 0;
            switch (q.op) {
                case CodigoOp::SUMA: r = a + b; break;
                case CodigoOp::RESTA: r = a - b; break;
                case CodigoOp::MULT: r = a * b; break;
                default:
                    if (b == 0) throw ErrorEjecucion("división entre cero");
                    r = a / b;
            }
            mem.escribirInt(q.res, entero(r));
        } else { // al menos un float
            double a = mem.leerNumero(q.izq), b = mem.leerNumero(q.der);
            double r = 0;
            switch (q.op) {
                case CodigoOp::SUMA: r = a + b; break;
                case CodigoOp::RESTA: r = a - b; break;
                case CodigoOp::MULT: r = a * b; break;
                default:
                    if (b == 0) throw ErrorEjecucion("división entre cero");
                    r = a / b;
            }
            mem.escribirFloat(q.res, r);
        }
    }

    void relacional(const Instruccion& q) {
        bool r;
        if (memoria::tipoDe(q.izq) == Tipo::INT && memoria::tipoDe(q.der) == Tipo::INT) {
            int a = mem.leerInt(q.izq), b = mem.leerInt(q.der);
            r = q.op == CodigoOp::MAYOR ? a > b : a < b;
        } else {
            double a = mem.leerNumero(q.izq), b = mem.leerNumero(q.der);
            r = q.op == CodigoOp::MAYOR ? a > b : a < b;
        }
        mem.escribirBool(q.res, r);
    }

    // read(ID): una palabra de la entrada, convertida al tipo de la variable
    void leer(int dir) {
        std::string palabra;
        if (!(entrada >> palabra)) throw ErrorEjecucion("read: ya no hay datos de entrada");
        Tipo t = memoria::tipoDe(dir);
        try {
            std::size_t usados = 0;
            if (t == Tipo::INT) {
                int v = std::stoi(palabra, &usados);
                if (usados == palabra.size()) return mem.escribirInt(dir, v);
            } else {
                double v = std::stod(palabra, &usados);
                if (usados == palabra.size()) return mem.escribirFloat(dir, v);
            }
        } catch (const std::logic_error&) { // invalid_argument / out_of_range
        }
        throw ErrorEjecucion("read: se esperaba un " + nombreTipo(t) + " y se leyó '" + palabra + "'");
    }

    // Valor de una direccion como lo muestra print
    std::string texto(int dir) {
        if (dir >= memoria::CTE_STRING) return mem.leerLetrero(dir);
        switch (memoria::tipoDe(dir)) {
            case Tipo::INT: return std::to_string(mem.leerInt(dir));
            case Tipo::BOOL: return mem.leerBool(dir) ? "true" : "false";
            default: {
                double v = mem.leerNumero(dir);
                std::ostringstream os;
                os << v;
                std::string s = os.str();
                // un float siempre se ve como float: 3 -> 3.0
                if (std::isfinite(v) && s.find_first_of(".e") == std::string::npos) s += ".0";
                return s;
            }
        }
    }

    // Revisa que un resultado quepa en int
    static int entero(long long v) {
        if (v > 2147483647LL || v < -2147483648LL) throw ErrorEjecucion("desbordamiento de int");
        return static_cast<int>(v);
    }

    // Revisa que el destino de un salto sea un cuadruplo que existe
    std::size_t destino(int cuadruplo) const {
        if (cuadruplo < 0 || static_cast<std::size_t>(cuadruplo) >= obj.instrucciones.size()) {
            throw ErrorEjecucion("salto a un cuádruplo inexistente: " + std::to_string(cuadruplo));
        }
        return static_cast<std::size_t>(cuadruplo);
    }

    const ProgramaObjeto& obj;
    MemoriaEjecucion mem;
    std::istream& entrada;
    std::ostream& salida;
    std::size_t ip = 0; // instruction pointer: cuadruplo actual
    bool inicioDeLinea = true; // para separar con espacio los elementos de un print
};
