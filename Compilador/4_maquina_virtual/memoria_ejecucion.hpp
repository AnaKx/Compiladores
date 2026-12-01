// ============================================================================
// memoria_ejecucion.hpp
// Fase 5: máquina virtual
//
//   texto ─► scanner ─► parser ─► semántica ─► cuádruplos ─► objeto ─► MÁQUINA VIRTUAL
//
// Qué hace:
//   Es la memoria "real" de la ejecución. Traduce cada dirección virtual de los
//   cuádruplos a una casilla concreta:
//
//     dirección ─► segmento (global/local/temporal/constante) ─► bloque
//               ─► tipo (int/float/bool/string)                ─► arreglo
//               ─► desplazamiento = dirección % 1000            ─► casilla
//
//   - Segmento global y segmento constante: un solo Bloque cada uno, vive todo
//     el programa.
//   - Segmentos local y temporal: viven dentro de un Marco (registro de
//     activación). Hay un marco por llamada; el de arriba de la pila de
//     ejecución es el actual. Así cada llamada recursiva tiene sus propias
//     locales y temporales aunque usen las mismas direcciones virtuales.
//   - ERA crea un marco "pendiente" (del tamaño que dice la función); PARAM
//     escribe en él; GOSUB lo pasa a la pila de ejecución. Los pendientes son
//     una pila porque un argumento puede ser otra llamada: f(g(x)).
//
//   Cada casilla empieza sin valor (std::optional vacío): leer una variable que
//   nunca se asignó es un error de ejecución.
//
// Papel en el proceso:
//   maquina_virtual.hpp lee y escribe solamente a través de esta clase.
//   Usa: programa_objeto.hpp, memoria.hpp, stack.hpp.
// ============================================================================

#pragma once

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "memoria.hpp"
#include "programa_objeto.hpp"
#include "stack.hpp"

class ErrorEjecucion : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Arreglos de un segmento: uno por tipo, del tamano que calculo el compilador
struct Bloque {
    std::vector<std::optional<int>> ints;
    std::vector<std::optional<double>> floats;
    std::vector<std::optional<bool>> bools;

    Bloque() = default;
    explicit Bloque(const Recursos& r) : ints(r.ints), floats(r.floats), bools(r.bools) {}
};

// Registro de activacion de una llamada (o de main)
struct Marco {
    int funcion = -1; // indice en ProgramaObjeto::funciones; -1 = main
    Bloque locales;
    Bloque temporales;
    std::size_t retorno = 0; // cuadruplo al que se regresa al terminar
};

class MemoriaEjecucion {
public:
    static constexpr std::size_t MAX_MARCOS = 10000; // profundidad maxima de llamadas

    explicit MemoriaEjecucion(const ProgramaObjeto& obj) : obj(obj), global(obj.globales) {
        cargarConstantes();
        Marco marcoMain;
        marcoMain.temporales = Bloque(obj.temporalesMain);
        pila.push(marcoMain);
    }

    // Funciones

    // ERA: reserva el marco de la funcion (no es el actual)
    void prepararMarco(int funcion) {
        const InfoFuncion& f = obj.funciones.at(funcion);
        Marco m;
        m.funcion = funcion;
        m.locales = Bloque(f.locales);
        m.temporales = Bloque(f.temporales);
        pendientes.push(m);
    }

    // PARAM: copia un valor del marco actual al parametro del marco pendiente
    void pasarParametro(int origen, int parametro) {
        if (pendientes.empty()) throw ErrorEjecucion("PARAM sin ERA");
        copiar(origen, parametro, pendientes.top());
    }

    // GOSUB: el marco pendiente pasa a ser el actual; guarda a donde regresar
    void activarMarco(int funcion, std::size_t retorno) {
        if (pendientes.empty() || pendientes.top().funcion != funcion) {
            throw ErrorEjecucion("GOSUB sin su ERA");
        }
        if (pila.size() >= MAX_MARCOS) {
            throw ErrorEjecucion("desbordamiento de pila: más de " + std::to_string(MAX_MARCOS) +
                                 " llamadas anidadas (¿recursión sin fin?)");
        }
        Marco m = std::move(pendientes.top());
        pendientes.pop();
        m.retorno = retorno;
        pila.push(std::move(m));
    }

    // ENDFUNC / RETURN: se destruye el marco actual; regresa el cuadruplo de regreso
    std::size_t liberarMarco() {
        if (pila.size() <= 1) throw ErrorEjecucion("ENDFUNC fuera de una función");
        std::size_t retorno = pila.top().retorno;
        pila.pop();
        return retorno;
    }

    const Marco& actual() { return pila.top(); }
    std::size_t profundidad() const { return pila.size(); }

    // Lectura y escritura por direccion virtual (en el marco actual)

    int leerInt(int dir) { return valor(casillaInt(dir, pila.top()), dir); }
    bool leerBool(int dir) { return valor(casillaBool(dir, pila.top()), dir); }

    // int o float, como double (operaciones mixtas)
    double leerNumero(int dir) {
        if (memoria::tipoDe(dir) == Tipo::INT) return leerInt(dir);
        return valor(casillaFloat(dir, pila.top()), dir);
    }

    const std::string& leerLetrero(int dir) {
        std::size_t i = static_cast<std::size_t>(dir - memoria::CTE_STRING);
        if (dir < memoria::CTE_STRING || i >= letreros.size()) {
            throw ErrorEjecucion("dirección de letrero inválida: " + std::to_string(dir));
        }
        return letreros[i];
    }

    void escribirInt(int dir, int v) { casillaInt(dir, pila.top()) = v; }
    void escribirFloat(int dir, double v) { casillaFloat(dir, pila.top()) = v; }
    void escribirBool(int dir, bool v) { casillaBool(dir, pila.top()) = v; }

    // '=' , PARAM y RETURN: copia segun el tipo del destino (int -> float se convierte)
    void copiar(int origen, int destino) { copiar(origen, destino, pila.top()); }

    // Nombre legible de una direccion (para los mensajes de error)
    std::string describir(int dir) {
        auto buscar = [&](const std::vector<std::pair<int, std::string>>& v) -> std::string {
            for (const auto& [d, n] : v) {
                if (d == dir) return "'" + n + "'";
            }
            return "";
        };
        std::string nombre;
        switch (memoria::segmentoDe(dir)) {
            case Segmento::GLOBAL: nombre = buscar(obj.variablesGlobales); break;
            case Segmento::LOCAL:
                if (pila.top().funcion >= 0) nombre = buscar(obj.funciones[pila.top().funcion].variables);
                break;
            case Segmento::TEMPORAL: nombre = "el temporal"; break;
            case Segmento::CONSTANTE: nombre = "la constante"; break;
        }
        return (nombre.empty() ? "la dirección" : nombre) + " (" + std::to_string(dir) + ")";
    }

private:
    void cargarConstantes() {
        for (const auto& [dir, texto] : obj.constantes) {
            if (dir >= memoria::CTE_STRING) {
                // viene con sus comillas: "hola" -> hola
                letreros.resize(dir - memoria::CTE_STRING + 1);
                letreros[dir - memoria::CTE_STRING] = texto.substr(1, texto.size() - 2);
            } else if (memoria::tipoDe(dir) == Tipo::INT) {
                agrandar(constantes.ints, dir) = std::stoi(texto);
            } else {
                agrandar(constantes.floats, dir) = std::stod(texto);
            }
        }
    }

    // Casilla de una constante; el arreglo crece hasta alcanzarla
    template <typename T>
    static std::optional<T>& agrandar(std::vector<std::optional<T>>& v, int dir) {
        std::size_t i = static_cast<std::size_t>(dir % memoria::TAM);
        if (v.size() <= i) v.resize(i + 1);
        return v[i];
    }

    // Lee en el marco actual y escribe en marcoDestino (PARAM escribe en el pendiente)
    void copiar(int origen, int destino, Marco& marcoDestino) {
        switch (memoria::tipoDe(destino)) {
            case Tipo::INT: {
                int v = leerInt(origen);
                casillaInt(destino, marcoDestino) = v;
                break;
            }
            case Tipo::FLOAT: {
                double v = leerNumero(origen);
                casillaFloat(destino, marcoDestino) = v;
                break;
            }
            case Tipo::BOOL: {
                bool v = leerBool(origen);
                casillaBool(destino, marcoDestino) = v;
                break;
            }
            default: throw ErrorEjecucion("no se puede escribir en " + std::to_string(destino));
        }
    }

    // Bloque al que pertenece la direccion
    Bloque& bloqueDe(int dir, Marco& m) {
        if (dir < memoria::GLOBAL_INT || dir >= memoria::FIN) {
            throw ErrorEjecucion("dirección inválida: " + std::to_string(dir));
        }
        switch (memoria::segmentoDe(dir)) {
            case Segmento::GLOBAL: return global;
            case Segmento::LOCAL: return m.locales;
            case Segmento::TEMPORAL: return m.temporales;
            default: return constantes;
        }
    }

    // Casilla de la direccion en el arreglo de su tipo; error si esta fuera de lo reservado
    template <typename T>
    std::optional<T>& casilla(std::vector<std::optional<T>>& arreglo, int dir, Tipo esperado) {
        std::size_t i = static_cast<std::size_t>(dir % memoria::TAM);
        if (memoria::tipoDe(dir) != esperado || i >= arreglo.size()) {
            throw ErrorEjecucion("dirección " + std::to_string(dir) +
                                 " fuera de la memoria reservada para " + nombreTipo(esperado));
        }
        return arreglo[i];
    }

    std::optional<int>& casillaInt(int dir, Marco& m) { return casilla(bloqueDe(dir, m).ints, dir, Tipo::INT); }
    std::optional<double>& casillaFloat(int dir, Marco& m) {
        return casilla(bloqueDe(dir, m).floats, dir, Tipo::FLOAT);
    }
    std::optional<bool>& casillaBool(int dir, Marco& m) { return casilla(bloqueDe(dir, m).bools, dir, Tipo::BOOL); }

    // Valor de una casilla; error si nunca se le asigno uno
    template <typename T>
    T valor(const std::optional<T>& c, int dir) {
        if (!c) throw ErrorEjecucion("se usó " + describir(dir) + " sin haberle asignado un valor");
        return *c;
    }

    const ProgramaObjeto& obj;
    Bloque global;
    Bloque constantes;
    std::vector<std::string> letreros; // constantes string (10000 + i)
    Stack<Marco> pila; // pila de ejecucion: marcos activos (abajo main)
    Stack<Marco> pendientes; // marcos creados por ERA que esperan su GOSUB
};
