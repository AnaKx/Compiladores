# BabyDuck

Scanner y parser generados con ANTLR4 a partir de `BabyDuck.g4`, un análisis
semántico que llena el Directorio de Funciones y las Tablas de Variables, la
traducción a cuádruplos con direcciones virtuales y una máquina virtual que los ejecuta.

## Requisitos (macOS)
```bash
brew install antlr antlr4-cpp-runtime
```

## Compilar y Probar
```bash
make # genera el código con ANTLR y compila ./compilador
make test # corre los programas de pruebas/ y las pruebas de tablas
make test_tablas # compila solo las pruebas del directorio de funciones
make test_cuadruplos # compila solo las pruebas de pilas y fila
make test_maquina # compila solo las pruebas de la máquina virtual
make cuadruplos # despliega cada programa de prueba y su fila de cuádruplos
make clean # borra lo generado
```

## Uso
```bash
./compilador programa.txt # acepta o rechaza el programa
./compilador --tokens --tree programa.txt # muestra tokens y árbol
./compilador --tablas programa.txt # muestra el directorio de funciones
./compilador --cuadruplos programa.txt # muestra los cuádruplos generados
./compilador --tablas --cuadruplos programa.txt # direcciones de cada variable/constante + cuádruplos
./compilador --objeto programa.txt # tamaños que reservará la máquina virtual
./compilador --ejecutar programa.txt # compila y ejecuta (read lee de la entrada estándar)
./compilador --ejecutar programa.txt < datos.txt # ejecuta leyendo los read de un archivo
```

## Archivos

Organizados en una carpeta por fase del compilador:

```
Compilador/
├── main.cpp                  corre todas las fases en orden
├── Makefile
├── 1_lexico_sintaxis/        Fase 1-2: scanner y parser
│   ├── BabyDuck.g4
│   ├── reporte_errores.hpp
│   └── generated/            código que genera ANTLR (no se edita)
├── 2_semantica/              Fase 3: análisis semántico
│   ├── cubo_semantico.hpp
│   ├── tablas.hpp
│   └── semantica.hpp
├── 3_codigo_intermedio/      Fase 4: generación de cuádruplos
│   ├── memoria.hpp
│   ├── cuadruplos.hpp
│   └── generador.hpp
├── 4_maquina_virtual/        Fase 5: ejecución
│   ├── programa_objeto.hpp
│   ├── memoria_ejecucion.hpp
│   └── maquina_virtual.hpp
├── estructuras/              Stack, Queue y Hash de la Tarea 1 (las usan varias fases)
│   ├── stack.hpp
│   ├── queue.hpp
│   └── hash.hpp
└── pruebas/                  mismas carpetas por fase (ver abajo)
```

- `1_lexico_sintaxis/BabyDuck.g4`: tokens (expresiones regulares) y reglas gramaticales.
- `1_lexico_sintaxis/reporte_errores.hpp`: sustituye el reporte de errores de ANTLR; imprime los errores léxicos y sintácticos con línea y columna y los cuenta.
- `main.cpp`: corre las fases en orden (scanner, parser, semántica + cuádruplos, programa objeto y máquina virtual) y junta sus errores.
- `2_semantica/semantica.hpp`: puntos neurálgicos (listener de ANTLR) que crean y llenan el directorio y validan declaraciones.
- `2_semantica/cubo_semantico.hpp`: cubo semántico (tipo resultado de cada operador).
- `2_semantica/tablas.hpp`: Directorio de Funciones y Tablas de Variables (ver abajo).
- `3_codigo_intermedio/generador.hpp`: puntos neurálgicos que traducen expresiones, estatutos lineales, `if`/`while` y llamadas a cuádruplos (ver abajo).
- `3_codigo_intermedio/memoria.hpp`: memoria virtual: segmentos, contadores de direcciones y tabla de constantes (ver abajo).
- `3_codigo_intermedio/cuadruplos.hpp`: pilas de operadores, operandos y tipos, y fila de cuádruplos (ver abajo).
- `4_maquina_virtual/programa_objeto.hpp`: convierte cuádruplos + directorio en el programa objeto que lee la VM (ver abajo).
- `4_maquina_virtual/memoria_ejecucion.hpp`: mapa de memoria de ejecución: bloques por segmento y marcos de activación (ver abajo).
- `4_maquina_virtual/maquina_virtual.hpp`: el ciclo que interpreta cada código de operación (ver abajo).
- `estructuras/stack.hpp`, `queue.hpp`, `hash.hpp`: plantillas `Stack`, `Queue` y `Hash` de la Tarea 1.

Los `#include` solo llevan el nombre del archivo (`#include "tablas.hpp"`): el Makefile pasa
`-I` con cada carpeta para que el compilador los encuentre.

### Pruebas

`pruebas/` sigue las mismas carpetas por fase:

```
pruebas/
├── correr_pruebas.sh                 corre todos los programas de prueba (lo usa make test)
├── 1_lexico_sintaxis/
│   ├── errores_lexicos/              deben rechazarse con un "Error léxico"
│   └── errores_sintacticos/          deben rechazarse con un "Error sintáctico"
├── 2_semantica/
│   ├── validos/                      programas completos que deben aceptarse
│   ├── errores/                      deben rechazarse con un "Error semántico"
│   └── unitarias/test_tablas.cpp     prueba unitaria de hash.hpp y tablas.hpp
├── 3_codigo_intermedio/
│   ├── programas/                    *.txt + *.esperado (salida de --tablas --cuadruplos)
│   ├── unitarias/test_cuadruplos.cpp prueba unitaria de pilas, fila y memoria virtual
│   ├── mostrar_cuadruplos.sh         imprime programa + directorio + cuádruplos (make cuadruplos)
│   └── salida_cuadruplos.txt         salida guardada de make cuadruplos
├── 4_maquina_virtual/
│   ├── programas/                    *.txt + *.entrada (opcional) + *.esperado (salida de --ejecutar)
│   ├── errores_ejecucion/            compilan, pero deben fallar con un "Error de ejecución"
│   └── unitarias/test_maquina.cpp    prueba unitaria de la memoria de ejecución y la VM
└── 5_presentacion/                   factorial y Fibonacci en main, iterativo y recursivo
```

El nombre de cada programa con error dice qué error tiene (p. ej.
`2_semantica/errores/var_no_declarada.txt`). `correr_pruebas.sh` revisa que se rechace
**y** que lo detecte la fase correcta. Las pruebas unitarias se compilan en su carpeta `unitarias/`.

## Directorio de Funciones y Tablas de Variables

`tablas.hpp` define:
- Todas las tablas hash (variables, funciones y constantes) son el `Hash<K, V>` de la Tarea 1
  (`hash.hpp`). Para el compilador se le agregó `find` const y `forEach` (recorrer todos los
  pares). `put` puede mover los valores al crecer, así que un puntero de `find` solo se usa
  hasta la siguiente alta en esa misma tabla.
- `TablaVariables`: tabla hash `nombre -> Variable{nombre, tipo, linea, direccion}` de un ámbito.
  Rechaza nombres repetidos en el mismo ámbito.
- `Funcion`: nombre, línea, cuádruplo donde empieza, tipos y direcciones de los parámetros en
  orden, su propia `TablaVariables` (parámetros + variables locales), su tipo de retorno
  (`void`, `int` o `float`) y sus recursos (cuántos locales y temporales de cada tipo usa; es lo
  que reservará `ERA`). Una función con tipo deja su valor en una variable global con su
  nombre (la escribe `RETURN`), con dirección `direccionRetorno` en el segmento global.
- `DirectorioFunciones`: nombre del programa, tabla de variables globales y tabla hash
  `nombre -> Funcion`. Lleva la función actual; `buscarVariable` busca primero en la
  función actual y después en las globales (una local puede ocultar a una global).

El directorio también guarda la `MemoriaVirtual`: al dar de alta una global, parámetro o local
le pide su dirección, y el generador le pide temporales y constantes. `--tablas` imprime la
dirección de cada variable, los recursos de cada función y de main, y la tabla de constantes.

Las llena `semantica.hpp`. Validaciones que hace al dar de alta: variable o parámetro repetido en el mismo ámbito,
función repetida, y nombres de función/global que choquen entre sí o con el nombre del
programa. Los errores se lanzan como `ErrorSemantico` con la línea.

## Memoria Virtual

`memoria.hpp` reparte direcciones por segmento y tipo (1000 por cada uno):

| Segmento | int | float | bool | string |
|---|---|---|---|---|
| Global | 1000–1999 | 2000–2999 | | |
| Local | 3000–3999 | 4000–4999 | | |
| Temporal | 5000–5999 | 6000–6999 | 7000–7999 | |
| Constante | 8000–8999 | 9000–9999 | | 10000–10999 |

- **Global**: variables del programa y el valor de regreso de cada función con tipo.
- **Local**: parámetros y variables de una función. Se reinicia al empezar cada función: cada
  llamada tendrá su propio registro de activación, así que `a` de una función y `n` de otra
  pueden ser ambas `3000`.
- **Temporal**: resultados intermedios (`bool` sólo existe aquí, lo producen `>` y `<`). Se
  reinicia por función y para main, porque en una función recursiva cada llamada necesita sus
  propios temporales.
- **Constante**: tabla hash (`Hash`) `valor -> dirección`; un valor repetido usa la misma dirección. Una
  constante con signo (`-2.5`) es su propia constante. Los letreros de `print` también son
  constantes.

Con la dirección se puede saber el segmento y el tipo (`memoria::segmentoDe`,
`memoria::tipoDe`), lo que usará la máquina virtual. Si un segmento se llena se reporta un
error semántico.

## Pilas y Fila de Cuádruplos

`stack.hpp` y `queue.hpp` son las plantillas `Stack<T>` y `Queue<T>` de la Tarea 1:
- `Stack<T>` (LIFO, sobre `std::vector`): `push`, `pop`, `top`, `empty`, `size`, `clear`.
- `Queue<T>` (FIFO, buffer circular que crece al doble): `enqueue`, `dequeue`, `front`,
  `empty`, `size`. Para los cuádruplos se le agregó `at(i)`: acceso por posición sin sacar
  elementos, para rellenar saltos pendientes e imprimir la fila.

`cuadruplos.hpp` las usa para definir:
- `Cuadruplo`: `(op, izq, der, res)`.
- `sacar(pila)`: hace `top()` + `pop()` y regresa el elemento.
- `EstructurasCodigo`: agrupa `poper` (`Stack<Op>`), `pilaO` (`Stack<int>`, direcciones),
  `ptipos` (`Stack<Tipo>`), `psaltos` (`Stack<size_t>`, saltos pendientes) y
  `cuadruplos` (`Queue<Cuadruplo>`). `pushOperando`/`popOperando`
  mueven operando y tipo juntos; `generar` agrega un cuádruplo, `siguiente` da el
  índice del próximo y `rellenar` pone el destino de un salto.

`Op::FONDO_FALSO` representa el `(` en la pila de operadores; no está en el cubo semántico.

## Traducción a Cuádruplos

`generador.hpp` (`GeneradorCuadruplos`, hereda de `AnalizadorSemantico`) agrega los puntos
neurálgicos que usan las pilas `POper`, `PilaO`, `PTipos` y la fila de cuádruplos:

| PN | Dónde | Acción |
|---|---|---|
| E1–E3 | al leer `+ -`, `* /`, `> <` | push del operador a POper |
| E4 | `(` | push del fondo falso |
| E5 | fin de factor | `)` saca el fondo falso; `ID` entra a PilaO con su dirección y tipo, una constante con su dirección de la tabla de constantes (`-x` genera `NEG`); luego, si el tope es `*` o `/`, genera |
| E6 | fin de término | si el tope es `+` o `-`, genera |
| E7 | fin de expresión | si el tope es `>` o `<`, genera |
| L1 | `ID = expresion ;` | `(=, valor, _, ID)` |
| L2 | `read(ID);` | `(read, _, _, ID)` |
| L3 | cada elemento de `print` | `(print, _, _, valor)`; un letrero usa su dirección de constante string |
| L4 | `;` de `print` | `(println, _, _, _)`: termina la línea |
| C1 | tras la condición de `if`/`while` | revisa que sea `bool`; `(GOTOF, cond, _, ?)` y push a PSaltos |
| C2 | `else` | `(GOTO, _, _, ?)`; rellena el GOTOF al inicio del else |
| C3 | fin del `if` | rellena el salto pendiente con el siguiente cuádruplo |
| C4 | inicio del `while` | push a PSaltos del punto de regreso |
| C5 | fin del `while` | `(GOTO, _, _, regreso)`; rellena el GOTOF |
| F1 | `ID (` | `(ERA, _, _, función)`; fondo falso para los argumentos |
| F2 | cada argumento | revisa su tipo contra el parámetro; `(PARAM, valor, _, dirParámetro)` (dirección local del k-ésimo parámetro) |
| F3 | `)` de la llamada | `(GOSUB, función, _, inicio)` |
| F4 | `(void \| type) ID` | guarda en el directorio el cuádruplo donde empieza la función |
| F5 | fin de la función | `(ENDFUNC, _, _, _)` |
| P1 | `program ID` | `(GOTO, _, _, ?)` hacia main |
| P2 | inicio de `main` | rellena el GOTO inicial |
| P3 | `end` | `(END, _, _, _)` |
| R1 | `return expresion ;` | revisa el tipo contra el de la función; `(RETURN, valor, _, dirRegreso)` |

En `factor`, una llamada a una función con tipo genera, después del `GOSUB`,
`(=, dirRegreso, _, tN)` y mete el temporal `tN` a PilaO con el tipo de retorno.

"Genera" = saca operador y dos operandos, revisa el cubo semántico, pide un temporal del tipo
resultante al ámbito actual, emite `(op, izq, der, tN)` y mete `tN` a PilaO. Así `* /` tienen
más precedencia que `+ -`, y éstos más que `> <`, y todos son asociativos a la izquierda.

Todos los operandos de los cuádruplos son direcciones virtuales; los destinos de
`GOTO`/`GOTOF`/`GOSUB` son números de cuádruplo y `ERA`/`GOSUB` nombran la función (la
máquina virtual busca en el directorio su inicio y sus recursos). Ejemplo
(`pruebas/3_codigo_intermedio/programas/retorno.txt`, `k` local en 3000, regreso de `factorial` en 1002):

```
return k * factorial(k - 1);
   4: (ERA, _, _, factorial)
   5: (-, 3000, 8001, 5000)     k - 1
   6: (PARAM, 5000, _, 3000)    al parámetro k de la nueva llamada
   7: (GOSUB, factorial, _, 1)
   8: (=, 1002, _, 5001)        copia el valor regresado a un temporal
   9: (*, 3000, 5001, 5002)
  10: (RETURN, 5002, _, 1002)
```

Errores de tipo que se detectan: operación sin tipo en el cubo (p. ej. `bool + int`),
asignación incompatible (`int = float`, `int = bool`), condición de `if`/`while` que no es
`bool`, argumento de tipo incompatible con su parámetro, usar una función `void` como valor
dentro de una expresión, `return` fuera de una función o en una función `void` (PN9),
`return` con un tipo incompatible con el de la función (R1) y función con tipo sin `return`
(PN5).

## Cuádruplos de Funciones (declaración e invocación)

Todos sus operandos son direcciones virtuales; los únicos campos que no lo son son el
destino de un salto (número de cuádruplo) y el nombre de la función en `ERA`/`GOSUB`
(que `programa_objeto.hpp` cambia por su índice en la tabla de funciones).

| Momento | Cuádruplo | Qué hará la máquina virtual |
|---|---|---|
| declaración `(void \| type) ID (` | — | F4 guarda en el directorio el cuádruplo de inicio, y al terminar sus recursos (locales y temporales por tipo) |
| fin de la declaración `] ;` | `(ENDFUNC, _, _, _)` | destruye el marco y regresa a quien llamó; si la función tiene tipo y llegó aquí sin `return`, es error de ejecución |
| `return exp ;` | `(RETURN, valor, _, dirRegreso)` | copia el valor al global de regreso de la función, destruye el marco y regresa (igual que ENDFUNC) |
| llamada `ID (` | `(ERA, _, _, función)` | crea un marco del tamaño de la función (aún no es el actual) |
| cada argumento | `(PARAM, valor, _, dirParámetro)` | copia el valor del marco actual a la dirección local del parámetro **en el marco nuevo** (int → float se convierte) |
| `)` | `(GOSUB, función, _, inicio)` | guarda el cuádruplo de regreso, el marco nuevo pasa a ser el actual y salta a `inicio` |
| llamada con tipo en una expresión | `(=, dirRegreso, _, tN)` | copia el valor regresado a un temporal antes de que otra llamada lo pise |

Ejemplo con llamadas anidadas (`pruebas/4_maquina_virtual/programas/llamadas_anidadas.txt`),
`suma(doble(x), suma(x, 1))`:

```
  26: (ERA, _, _, suma)          marco pendiente de suma (externa)
  27: (ERA, _, _, doble)         marco pendiente de doble (encima)
  28: (PARAM, 1000, _, 3000)     x -> a de doble
  29: (GOSUB, doble, _, 6)
  30: (=, 1003, _, 5000)         t0 = regreso de doble
  31: (PARAM, 5000, _, 3000)     t0 -> a de suma (externa)
  32: (ERA, _, _, suma)          otro marco de suma (interna)
  33: (PARAM, 1000, _, 3000)
  34: (PARAM, 8000, _, 3001)
  35: (GOSUB, suma, _, 1)
  36: (=, 1002, _, 5001)         t1 = regreso de suma (interna)
  37: (PARAM, 5001, _, 3001)     t1 -> b de suma (externa)
  38: (GOSUB, suma, _, 1)
  39: (=, 1002, _, 5002)
```

## Programa Objeto

`programa_objeto.hpp` (`construirObjeto`) es el puente entre el compilador y la máquina
virtual: la VM no conoce ANTLR, el árbol ni las tablas de nombres, solo esto:

| Parte | Contenido |
|---|---|
| `instrucciones` | cada cuádruplo como `Instruccion{CodigoOp, izq, der, res}` con enteros (`NADA = -1` es `_`) |
| `funciones` | `InfoFuncion`: nombre, cuádruplo de inicio, recursos locales y temporales (tamaño del marco), si es void, dirección de regreso y nombres de sus variables |
| `globales` | cuántos int/float tiene el segmento global (variables + regresos de función) |
| `temporalesMain` | tamaño del bloque temporal del marco de main |
| `constantes` | `(dirección, valor)` de la tabla de constantes |
| `variablesGlobales` | `(dirección, nombre)`, solo para los mensajes de error |

`./compilador --objeto programa.txt` imprime lo que reservará cada segmento y marco.

## Mapa de Memoria de Ejecución

`memoria_ejecucion.hpp` (`MemoriaEjecucion`) es la memoria real. Una dirección virtual se
traduce en tres pasos:

```
dirección (p. ej. 4001)
   │  memoria::segmentoDe  ─►  LOCAL          ─► ¿qué bloque?   (global / marco actual / constantes)
   │  memoria::tipoDe      ─►  FLOAT          ─► ¿qué arreglo?  (ints / floats / bools / letreros)
   └  dirección % 1000     ─►  1              ─► casilla floats[1] del bloque local del marco actual
```

```
 ┌──────────────── MemoriaEjecucion ────────────────┐
 │ global       Bloque  ints[g.ints] floats[g.floats]│  vive todo el programa
 │ constantes   Bloque  ints / floats  + letreros[]  │  se carga de la tabla de constantes
 │                                                   │
 │ pila         Stack<Marco>  (pila de ejecución)    │
 │   ┌───────────────────────────────┐ ◄─ actual     │
 │   │ Marco fibonacci (n = 1)       │               │
 │   │  locales    ints[1]           │               │
 │   │  temporales ints[5] bools[1]  │               │
 │   │  retorno = 19                 │               │
 │   ├───────────────────────────────┤               │
 │   │ Marco fibonacci (n = 2) ...   │               │
 │   ├───────────────────────────────┤               │
 │   │ Marco main                    │               │
 │   │  temporales ints[3] bools[1]  │               │
 │   └───────────────────────────────┘               │
 │ pendientes   Stack<Marco>  creados por ERA,       │
 │                            esperan su GOSUB       │
 └───────────────────────────────────────────────────┘
```

Estructuras auxiliares:

- `Bloque`: un `std::vector<std::optional<T>>` por tipo (`int`, `double`, `bool`), del tamaño
  exacto que calculó el compilador (`Recursos`). Cada casilla empieza vacía: leer una variable
  que nunca se asignó es un error de ejecución.
- `Marco` (registro de activación): índice de la función (`-1` = main), su bloque local, su
  bloque temporal y el cuádruplo al que regresa. Cada llamada tiene el suyo, por eso la
  recursión funciona aunque todas las llamadas usen las mismas direcciones (3000, 5000, …).
- Pila de ejecución (`Stack<Marco>` de la Tarea 1): el tope es el marco actual; abajo siempre
  está main. Máximo 10 000 marcos (más es "desbordamiento de pila").
- Pila de marcos pendientes (`Stack<Marco>`): `ERA` crea el marco y `PARAM` escribe en él
  mientras los argumentos se siguen evaluando en el marco del que llama. Es una pila porque un
  argumento puede ser otra llamada (`f(g(x))`: ERA f, ERA g, …, GOSUB g, …, GOSUB f).
- `ip` (instruction pointer) en la máquina virtual: el cuádruplo actual. El de regreso se
  guarda en el marco, así que no hace falta otra pila de saltos.

## Máquina Virtual

`maquina_virtual.hpp` (`MaquinaVirtual::ejecutar`) repite: toma `instrucciones[ip]`, la
interpreta y mueve `ip` (al siguiente o al destino del salto) hasta `END`.

| Código | Cuádruplo | Acción |
|---|---|---|
| `+ - * /` | `(op, a, b, t)` | si `t` es int: operación entera (`/` trunca); si no, en float. Revisa división entre cero y desbordamiento de int |
| `> <` | `(op, a, b, t)` | compara (int con int, o como float) y escribe un bool |
| `=` | `(=, a, _, x)` | copia según el tipo del destino (int → float se convierte) |
| `NEG` | `(NEG, a, _, t)` | `t = -a` |
| `read` | `(read, _, _, x)` | lee una palabra de la entrada y la convierte al tipo de `x`; error si no es válida o ya no hay datos |
| `print` | `(print, _, _, a)` | imprime el valor (letrero sin comillas, float siempre con punto, bool como `true`/`false`), separado por un espacio del anterior |
| `println` | `(println, _, _, _)` | salto de línea |
| `GOTO` | `(GOTO, _, _, n)` | `ip = n` |
| `GOTOF` | `(GOTOF, c, _, n)` | si `c` es falso, `ip = n` |
| `ERA` | `(ERA, _, _, f)` | marco pendiente para `f` |
| `PARAM` | `(PARAM, a, _, p)` | `a` (marco actual) → `p` (marco pendiente) |
| `GOSUB` | `(GOSUB, f, _, n)` | activa el marco pendiente con regreso `ip + 1`; `ip = n` |
| `RETURN` | `(RETURN, a, _, r)` | `r = a` (global), destruye el marco, `ip = regreso` |
| `ENDFUNC` | `(ENDFUNC, _, _, _)` | destruye el marco, `ip = regreso` (error si la función tiene tipo) |
| `END` | `(END, _, _, _)` | termina |

Errores de ejecución (salen como `Error de ejecución [cuádruplo N]: …` y el programa regresa
1): división entre cero, desbordamiento de int, variable usada sin valor, `read` con un dato
inválido o sin datos, función con tipo que termina sin `return` y recursión sin fin.
Cada uno tiene su programa en `pruebas/4_maquina_virtual/errores_ejecucion/`.

Ejemplo:

```bash
./compilador --ejecutar pruebas/4_maquina_virtual/programas/recursion.txt
```

```
n = 0 factorial: 1 fibonacci: 0
n = 1 factorial: 1 fibonacci: 1
...
n = 10 factorial: 3628800 fibonacci: 55
```

## Casos de Prueba

`make test` corre **58 casos** de punta a punta (más tres pruebas unitarias). Cada caso dice
`OK` solo si el compilador lo acepta/rechaza como se espera **y** en la fase correcta; los
programas que se ejecutan comparan su salida completa contra un `.esperado`.

```bash
make test
```

```
OK     pruebas/1_lexico_sintaxis/errores_lexicos/caracter_invalido.txt
...
OK     pruebas/4_maquina_virtual/errores_ejecucion/variable_sin_valor.txt
Todas las pruebas de tablas pasaron.
Todas las pruebas de pilas, fila y memoria pasaron.
Todas las pruebas de la máquina virtual pasaron.
```

### Programas que se ejecutan (`4_maquina_virtual/programas/`)

| Caso | Qué demuestra | Salida (resumen del `.esperado`) |
|---|---|---|
| `aritmetica` | `+ - * /` en int y float, división entera, mezcla int/float, precedencia, paréntesis, `> <`, signo negativo | `precedencia: 13 27 4 2`, `relacionales: true false true true` |
| `entrada` | `read` de int y float, `while`, acumuladores | con entrada `4 1.5 2 3.25 10`: `leidos: 4 suma: 16.75 promedio: 4.1875` |
| `llamadas_anidadas` | llamadas como argumento de otra llamada (`suma(doble(x), suma(x, 1))`), parámetro int → float, funciones void, locales que ocultan globales | `suma(doble(x), suma(x, 1)) = 10`, `x global sigue en 3` |
| `primos` | `while` dentro de `while`, `if`/`else`, función con tipo que se llama en una condición | los primos menores que 30 y `primos menores que 30: 10` |
| `recursion` | recursión simple (`factorial`) y doble (`fibonacci`): cada llamada tiene su propio marco | `n = 10 factorial: 3628800 fibonacci: 55` |

Ejemplo de demostración:

```bash
./compilador --ejecutar pruebas/4_maquina_virtual/programas/entrada.txt < pruebas/4_maquina_virtual/programas/entrada.entrada
```

### Presentación (`5_presentacion/`)

Factorial (entrada `10`) y serie de Fibonacci (entrada `15`), cada uno de tres formas: todo en
`main` (`*_main`), con una función iterativa (`*_iterativo`) y con una función recursiva
(`*_recursivo`). Las tres versiones de cada uno deben dar la misma tabla de resultados.

```bash
./compilador --ejecutar pruebas/5_presentacion/factorial_recursivo.txt
```

### Errores de ejecución (`4_maquina_virtual/errores_ejecucion/`)

Compilan sin errores pero la máquina virtual los detiene:

| Caso | Mensaje |
|---|---|
| `division_cero` | `Error de ejecución [cuádruplo 3]: división entre cero` |
| `desbordamiento_int` | `Error de ejecución [cuádruplo 4]: desbordamiento de int` |
| `variable_sin_valor` | `Error de ejecución [cuádruplo 1]: se usó 'local' (3001) sin haberle asignado un valor` |
| `entrada_invalida` | `Error de ejecución [cuádruplo 1]: read: se esperaba un int y se leyó 'hola'` |
| `sin_entrada` | `Error de ejecución [cuádruplo 1]: read: ya no hay datos de entrada` |
| `funcion_sin_return` | `Error de ejecución [cuádruplo 4]: la función 'positivo' terminó sin ejecutar return` |
| `recursion_infinita` | `Error de ejecución [cuádruplo 4]: desbordamiento de pila: más de 10000 llamadas anidadas (¿recursión sin fin?)` |

### Código intermedio (`3_codigo_intermedio/programas/`)

Se compara la salida de `--tablas --cuadruplos` (directorio, direcciones, constantes y
cuádruplos) contra el `.esperado`:

| Caso | Qué demuestra |
|---|---|
| `lineales` | asignación, `read`, `print` con letreros y expresiones |
| `precedencia` | orden de `* /` sobre `+ -` sobre `> <`, paréntesis (fondo falso), signo |
| `control` | `GOTOF`/`GOTO` de `if`, `if`/`else` y `while`, con saltos rellenados |
| `direcciones` | direcciones por segmento y tipo, constantes repetidas con una sola dirección |
| `llamadas_y_ambitos` | `ERA`/`PARAM`/`GOSUB`/`ENDFUNC`, locales que reinician en 3000 |
| `retorno` | `RETURN` y la copia del valor regresado a un temporal (`factorial` recursivo) |

### Errores de compilación

Cada archivo se llama como el error que contiene; se revisa que lo reporte la fase correcta,
con línea y columna:

| Fase | Casos | Ejemplo |
|---|---|---|
| Léxico (4) | `caracter_invalido`, `diferente` (`!=` no existe), `id_inicia_con_guion_bajo`, `string_multilinea` | `Error léxico [línea 3, columna 14]: token recognition error at: '@'` |
| Sintáctico (5) | `falta_end`, `falta_punto_y_coma`, `if_sin_punto_y_coma`, `igual_igual`, `string_en_asignacion` | `Error sintáctico [línea 3, columna 1]: missing ';' at 'main'` |
| Semántico (22) | declaraciones dobles (variable, parámetro, función, global = función/programa), no declaradas, tipos incompatibles (asignación, aritmética, condición, argumento, `return`), número de argumentos, `return` en main/void, función sin `return`, void en expresión | `Error semántico [línea 3, columna 8]: 'f' espera 2 argumento(s) y recibió 1` |

### Programas válidos (`2_semantica/validos/`)

`minimo` (programa vacío), `ambitos` (locales vs. globales) y `completo` (todos los
estatutos) deben aceptarse.

### Pruebas unitarias

- `2_semantica/unitarias/test_tablas.cpp`: `Hash`, altas y búsquedas en el directorio, ocultamiento de globales.
- `3_codigo_intermedio/unitarias/test_cuadruplos.cpp`: `Stack`, `Queue`, rellenado de saltos, contadores de memoria y segmento lleno.
- `4_maquina_virtual/unitarias/test_maquina.cpp`: traducción dirección → casilla, marcos de activación y un programa objeto armado a mano.

## Cobertura de la Rúbrica

| Dimensión | Dónde está | Pruebas |
|---|---|---|
| A. Expresiones aritméticas y relacionales | cubo semántico, PN E1–E7, VM `+ - * / > < NEG` | `aritmetica`, `precedencia`, `bool_en_aritmetica` |
| B. Estatutos de interacción | PN L2–L4, VM `read`/`print`/`println` | `entrada`, `lineales`, `entrada_invalida`, `sin_entrada` |
| C. Control de flujo | PN C1–C5, VM `GOTO`/`GOTOF` | `control`, `primos`, `condicion_no_bool` |
| D. Cambios de contexto (funciones) | PN F1–F5 y R1, marcos de activación, `ERA`/`GOSUB`/`RETURN`/`ENDFUNC` | `recursion`, `llamadas_anidadas`, `retorno`, `recursion_infinita` |
| E. Parametrización | PN F2 (tipo y número de argumentos), `PARAM` al marco pendiente | `llamadas_anidadas`, `argumento_tipo`, `num_argumentos` |
| F. Documentación | este README y el encabezado de cada archivo | — |
| G. Estructuras de compilación y mapa de memoria | secciones *Directorio de Funciones*, *Memoria Virtual*, *Pilas y Fila*, *Mapa de Memoria de Ejecución* | `test_tablas`, `test_cuadruplos`, `test_maquina` |
| H. Casos de prueba | esta sección y `make test` | 58 casos + 3 unitarias |

Eficiencia: cada marco reserva exactamente los locales y temporales que calculó el
compilador para esa función (no un bloque fijo de 1000), las constantes repetidas comparten
dirección, los temporales se reinician por función y la VM traduce cada dirección con
comparaciones y aritmética (`/ 1000`, `% 1000`), sin tablas de búsqueda.
