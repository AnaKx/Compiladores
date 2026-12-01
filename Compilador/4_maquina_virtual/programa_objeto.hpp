// ============================================================================
// programa_objeto.hpp
// Fase 5: máquina virtual (puente entre el compilador y la ejecución)
//
//   texto ─► scanner ─► parser ─► semántica ─► cuádruplos ─► OBJETO ─► MÁQUINA VIRTUAL
//
// Qué hace:
//   Convierte lo que produjo el compilador (fila de cuádruplos en texto,
//   directorio de funciones y tabla de constantes) en un "programa objeto":
//   - cada cuádruplo pasa a una Instruccion con un código de operación numérico
//     (CodigoOp) y tres enteros (direcciones virtuales, número de cuádruplo o
//     índice de función);
//   - cada función queda en una tabla (InfoFuncion) con lo que la máquina
//     virtual necesita: dónde empieza, cuánta memoria pide ERA y dónde deja su
//     valor de regreso;
//   - los tamaños del segmento global y de los temporales de main;
//   - las constantes (dirección -> valor en texto).
//
// Papel en el proceso:
//   La máquina virtual (maquina_virtual.hpp) solo conoce este objeto: no
//   depende de ANTLR, del árbol ni de las tablas de nombres.
//   Usa: tablas.hpp, cuadruplos.hpp, memoria.hpp.
// ============================================================================

#pragma once

#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "cuadruplos.hpp"
#include "memoria.hpp"
#include "tablas.hpp"

// Codigos de operacion que interpreta la maquina virtual
enum class CodigoOp {
    SUMA, RESTA, MULT, DIV, MAYOR, MENOR, ASIGNA, NEG,
    READ, PRINT, PRINTLN,
    GOTO, GOTOF,
    ERA, PARAM, GOSUB, RETURN, ENDFUNC,
    END
};

constexpr int NADA = -1; // campo vacio "_"

struct Instruccion {
    CodigoOp op;
    int izq = NADA;
    int der = NADA;
    int res = NADA;
};

// Lo que la maquina virtual sabe de cada funcion
struct InfoFuncion {
    std::string nombre;
    int inicio = 0; // primer cuadruplo
    Recursos locales; // parametros + variables (tamano del bloque local del marco)
    Recursos temporales; // tamano del bloque temporal del marco
    bool esVoid = true;
    int direccionRetorno = NADA; // global donde RETURN deja el valor
    std::vector<std::pair<int, std::string>> variables; // (direccion, nombre) para los mensajes de error
};

struct ProgramaObjeto {
    std::vector<Instruccion> instrucciones;
    std::vector<InfoFuncion> funciones; // ERA / GOSUB guardan el indice de esta tabla
    Recursos globales; // tamano del segmento global
    Recursos temporalesMain; // tamano del bloque temporal del marco de main
    std::vector<std::pair<int, std::string>> constantes; // (direccion, valor)
    std::vector<std::pair<int, std::string>> variablesGlobales; // (direccion, nombre)
};

namespace objeto_detalle {
// Operador del cuadruplo (texto) -> codigo de operacion
inline CodigoOp codigoDe(const std::string& op) {
    static const std::pair<const char*, CodigoOp> tabla[] = {
        {"+", CodigoOp::SUMA}, {"-", CodigoOp::RESTA}, {"*", CodigoOp::MULT},
        {"/", CodigoOp::DIV}, {">", CodigoOp::MAYOR}, {"<", CodigoOp::MENOR},
        {"=", CodigoOp::ASIGNA}, {"NEG", CodigoOp::NEG}, {"read", CodigoOp::READ},
        {"print", CodigoOp::PRINT}, {"println", CodigoOp::PRINTLN}, {"GOTO", CodigoOp::GOTO},
        {"GOTOF", CodigoOp::GOTOF}, {"ERA", CodigoOp::ERA}, {"PARAM", CodigoOp::PARAM},
        {"GOSUB", CodigoOp::GOSUB}, {"RETURN", CodigoOp::RETURN},
        {"ENDFUNC", CodigoOp::ENDFUNC}, {"END", CodigoOp::END},
    };
    for (const auto& [texto, codigo] : tabla) {
        if (op == texto) return codigo;
    }
    throw std::runtime_error("código de operación desconocido: " + op);
}

// Campo del cuadruplo -> entero (vacio = NADA)
inline int numero(const std::string& campo) { return campo.empty() ? NADA : std::stoi(campo); }
}  // namespace objeto_detalle

// Arma el programa objeto a partir del directorio y la fila de cuadruplos
inline ProgramaObjeto construirObjeto(const DirectorioFunciones& dir, const EstructurasCodigo& codigo) {
    using namespace objeto_detalle;
    ProgramaObjeto obj;

    // Tabla de funciones: nombre -> indice (ERA/GOSUB llevan el nombre en el cuadruplo)
    Hash<std::string, int> indice;
    for (const Funcion* f : dir.funcionesEnOrden()) {
        indice.put(f->nombre, static_cast<int>(obj.funciones.size()));
        InfoFuncion info{f->nombre, f->inicio, f->locales, f->temporales, f->esVoid, f->direccionRetorno, {}};
        for (const Variable* v : f->variables.enOrden()) info.variables.push_back({v->direccion, v->nombre});
        obj.funciones.push_back(info);
        if (!f->esVoid) obj.variablesGlobales.push_back({f->direccionRetorno, "regreso de " + f->nombre});
    }
    for (const Variable* v : dir.variablesGlobales().enOrden()) {
        obj.variablesGlobales.push_back({v->direccion, v->nombre});
    }
    auto funcion = [&](const std::string& nombre) {
        const int* i = indice.find(nombre);
        if (!i) throw std::runtime_error("función desconocida en los cuádruplos: " + nombre);
        return *i;
    };

    for (std::size_t i = 0; i < codigo.cuadruplos.size(); i++) {
        const Cuadruplo& c = codigo.cuadruplos.at(i);
        Instruccion ins{codigoDe(c.op)};
        if (ins.op == CodigoOp::ERA) {
            ins.izq = funcion(c.res); // (ERA, _, _, funcion)
        } else if (ins.op == CodigoOp::GOSUB) {
            ins.izq = funcion(c.izq); // (GOSUB, funcion, _, inicio)
            ins.res = numero(c.res);
        } else {
            ins.izq = numero(c.izq);
            ins.der = numero(c.der);
            ins.res = numero(c.res);
        }
        obj.instrucciones.push_back(ins);
    }

    obj.globales = dir.recursosGlobal();
    obj.temporalesMain = dir.recursosMain();
    obj.constantes = dir.memoriaVirtual().constantes();
    return obj;
}

// Resumen del objeto (--objeto): lo que la VM reserva en cada segmento
inline void imprimirObjeto(std::ostream& os, const ProgramaObjeto& obj) {
    os << "Segmento global: " << obj.globales << "\n";
    os << "Segmento constante: " << obj.constantes.size() << " valor(es)\n";
    os << "Marco de main: locales (0 int, 0 float, 0 bool), temporales (" << obj.temporalesMain
       << ")\n";
    for (std::size_t i = 0; i < obj.funciones.size(); i++) {
        const InfoFuncion& f = obj.funciones[i];
        os << "Función #" << i << " " << f.nombre << ": inicio " << f.inicio << ", locales ("
           << f.locales << "), temporales (" << f.temporales << ")";
        if (!f.esVoid) os << ", regreso en " << f.direccionRetorno;
        os << "\n";
    }
}
