# EnigmaCrack

Emulador de la máquina **Enigma I / M3** en C++ y **ataque criptoanalítico** que recupera la llave de un mensaje cifrado **sin conocerla**: prueba por fuerza bruta todos los órdenes de rotores y posiciones iniciales, y califica cada descifrado según qué tanto se parece al español.

Proyecto final de **COM 0060 — Programación Avanzada**.

---

## Contenido

- [Qué hace](#qué-hace)
- [Requisitos](#requisitos)
- [Compilar](#compilar)
- [Uso](#uso)
- [Pruebas](#pruebas)
- [Benchmark](#benchmark)
- [Cómo funciona](#cómo-funciona)
- [Formatos de archivo](#formatos-de-archivo)
- [Estructura del proyecto](#estructura-del-proyecto)
- [Requisitos técnicos de la materia](#requisitos-técnicos-de-la-materia)
- [Alcance y limitaciones](#alcance-y-limitaciones)

---

## Qué hace

- **Máquina Enigma configurable:** 5 rotores históricos (I–V) con sus muescas reales, reflectores B y C, anillos (*Ringstellung*), posiciones iniciales (*Grundstellung*) y tablero de clavijas (*Steckerbrett*) con hasta 10 pares.
- **Avance de rotores con *double-stepping***, verificado contra mensajes de prueba conocidos.
- **Cifrar = descifrar:** el reflector hace el circuito simétrico, así que descifrar es volver a cifrar con la misma configuración inicial.
- **Programa de consola** con los comandos `cifrar`, `descifrar`, `atacar`, `entrenar`, `guardar`, `cargar` y `bitacora`. Los mensajes se leen de un argumento o de un archivo de texto.
- **Modelo del idioma:** cuenta los bigramas, trigramas o cuadrigramas de un corpus en español (*Don Quijote*) y lo guarda en un archivo binario para no recalcularlo.
- **Ataque por fuerza bruta** sobre 60 órdenes de rotores × 17,576 posiciones = **1,054,560 llaves**, en **dos fases**: índice de coincidencia para filtrar candidatos y n-gramas para ordenarlos. Devuelve las **mejores configuraciones ordenadas por puntaje**.
- **Benchmark reproducible** del ataque completo, medido con `std::chrono`.
- **Bitácora** de ataques en un archivo binario de acceso aleatorio.

---

## Requisitos

| Herramienta | Versión probada |
|---|---|
| CMake | ≥ 3.16 (probado con 3.22) |
| Compilador C++17 | g++ 11.4 |
| Sistema | Linux |

---

## Compilar

```bash
cmake -S . -B build
cmake --build build -j
```

Por defecto se compila en **Release**: el ataque prueba más de un millón de configuraciones y sin optimizar es unas 10 veces más lento.

Para compilar con **AddressSanitizer / UndefinedBehaviorSanitizer** (detectar fugas y errores de memoria):

```bash
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=RelWithDebInfo \
      -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -g"
cmake --build build-asan -j
cd build-asan && ctest --output-on-failure
```

---

## Uso

Todos los ejemplos se corren desde `build/`. `./enigma ayuda` muestra todas las opciones.

### Flujo completo

```bash
cd build

# 1. Entrenar el modelo de trigramas (una sola vez)
./enigma entrenar --corpus ../data/corpus_quijote_es.txt
#   Modelo de 3-gramas: 1640775 3-gramas contados, guardado en model3.bin

# 2. Cifrar el mensaje de ejemplo
./enigma cifrar --rotors V-I-III --positions KDO --file ../data/mensaje_ejemplo.txt --out cifrado.txt

# 3. Atacar el mensaje cifrado sin conocer la llave
./enigma atacar --file cifrado.txt --save clave.cfg

# 4. Descifrar con la llave recuperada
./enigma descifrar --config clave.cfg --file cifrado.txt

# 5. Consultar la bitácora
./enigma bitacora
```

Salida real del ataque:

```
Ataque: 112 letras, 60 ordenes x 17576 posiciones, reflector B, puntaje: IndexOfCoincidence -> 3-gram
Tiempo: 8.59 s

#   Rotores    Posiciones       Puntaje   Texto
1   V-I-III    KDO            -341.9504   ELATAQUECOMENZARAALAMANECERCUANDOLASTROP...
2   IV-V-II    VWH            -579.5404   OSNHJOHOAUEEGVURALGCRVOPVCYGVEREPRXWERNW...
3   I-III-IV   OAC            -580.5074   VXQYXMAXGEAMSAZEEEVGLIMOCNMYUETRMIEVAVEP...
4   IV-II-III  FNB            -588.6799   FXECZROAESUUDWUQTRYDEPEELEJXYFUEMCBKYWHE...
5   IV-V-III   YFF            -592.6470   FPHNJBUJFAENJTHHTYJKNMKJGEXVHZLIBLNCRITE...

Mejor configuracion: V-I-III | reflector B | rings AAA | positions KDO | plugboard -
Texto descifrado:
ELATAQUECOMENZARAALAMANECERCUANDOLASTROPASCRUCENELRIOTODASLASUNIDADESDEBENMANTENERSILENCIODERADIOHASTANUEVAORDEN

Registrado en la bitacora bitacora.bin (entrada 0)
Mejor configuracion guardada en clave.cfg
```

Descifrar con la llave guardada y consultar la bitácora:

```
$ ./enigma descifrar --config clave.cfg --file cifrado.txt
Configuracion: V-I-III | reflector B | rings AAA | positions KDO | plugboard -
Descifrado: ELATAQUECOMENZARAALAMANECERCUANDOLASTROPASCRUCENELRIOTODASLASUNIDADESDEBENMANTENERSILENCIODERADIOHASTANUEVAORDEN

$ ./enigma bitacora
Bitacora bitacora.bin: 1 entrada(s)

0    2026-12-03 08:51:30  V-I-III | reflector B | rings AAA | positions KDO | plugboard -
     puntaje -341.9504 (IndexOfCoincidence -> 3-gram), 8.59 s, 1 hilo(s), 112 letras
```

### Comandos

| Comando | Qué hace | Opciones |
|---|---|---|
| `cifrar` | Cifra un mensaje. | configuración + mensaje + `--out` |
| `descifrar` | Descifra un mensaje (misma operación que cifrar). | configuración + mensaje + `--out` |
| `guardar` | Guarda una configuración en un archivo binario. | configuración + `--out ARCHIVO` (obligatorio) |
| `cargar` | Muestra una configuración guardada. | `--config ARCHIVO` (obligatorio) |
| `entrenar` | Cuenta los n-gramas de un corpus y guarda el modelo. | `--corpus ARCHIVO` (obligatorio), `--n 2\|3\|4` (3), `--model` (`model<N>.bin`) |
| `atacar` | Recupera la configuración de un mensaje cifrado. | mensaje + opciones de ataque |
| `bitacora` | Muestra la bitácora, completa o una sola entrada. | `--log` (`bitacora.bin`), `--entry N` |
| `interactivo` | Pide los pares del tablero y un mensaje por teclado y cifra con I-II-III, B, AAA. | — |
| `ayuda` | Muestra la ayuda. | — |

**Configuración:**

| Opción | Ejemplo | Por defecto |
|---|---|---|
| `--config ARCHIVO` | `--config clave.cfg` | — (las demás opciones la modifican) |
| `--rotors` | `--rotors IV-II-V` | `I-II-III` |
| `--reflector` | `--reflector C` | `B` |
| `--rings` | `--rings BUL` | `AAA` |
| `--positions` | `--positions QEV` | `AAA` |
| `--plugboard` | `--plugboard "AQ EZ RT"` | sin pares |

**Mensaje:** `--text "MENSAJE"` o `--file ARCHIVO` (exactamente uno). Se ignoran espacios, signos y números; las minúsculas se pasan a mayúsculas.

**Opciones de ataque:**

| Opción | Qué hace | Por defecto |
|---|---|---|
| `--scorer both\|ioc\|ngram` | `both`: fase 1 con índice de coincidencia, fase 2 con n-gramas. `ioc` o `ngram`: un solo método. | `both` |
| `--model ARCHIVO` | Modelo de n-gramas entrenado. | `model<N>.bin` |
| `--corpus ARCHIVO` | Entrena el modelo en el momento en vez de cargarlo. | — |
| `--n 2\|3\|4` | Tamaño de los n-gramas. | `3` |
| `--top N` | Cuántas configuraciones mostrar. | `5` |
| `--candidates N` | Cuántos candidatos pasan de la fase 1 a la fase 2. | `200` |
| `--reflector B\|C` | Reflector que se supone. | `B` |
| `--log ARCHIVO` | Bitácora donde se registra el ataque. | `bitacora.bin` |
| `--save ARCHIVO` | Guarda la mejor configuración. | — |

Las entradas inválidas (rotor repetido o desconocido, letras que no son A–Z, pares repetidos, archivos dañados, opciones desconocidas) se reportan con un mensaje claro y el programa termina con código 1, sin caerse.

---

## Pruebas

```bash
ctest --test-dir build --output-on-failure
```

Para ver la salida completa de una sola prueba:

```bash
./build/test_attack
ctest --test-dir build -R test_attack -V
```

| Prueba | Qué verifica |
|---|---|
| `test_rotor_single` | Un cable del rotor I: `A → E` y regreso. |
| `test_rotor_wiring` | Las 26 conexiones del rotor I, ida y vuelta. |
| `test_rotor_position` | El efecto de la posición del rotor sobre el cifrado. |
| `test_machine` | Vectores conocidos (`AAAAA → BDZGO`), *double-stepping* (`ADU → ADV → AEW → BFX`), descifrado, que ninguna letra se cifre a sí misma y el manejo de configuraciones inválidas. |
| `test_frequency_table` | Índice en base 26, conteo, regla de tres (copia y asignación), normalización con acentos UTF-8, entrenamiento, guardar/cargar en binario y rechazo de archivos corruptos sin modificar la tabla. |
| `test_attack` | Índice de coincidencia, trigramas, polimorfismo de `Scorer`, los 60 órdenes, recuperación de la llave, top-N ordenado y ataque en dos fases. |
| `test_configuration` | `Plugboard::operator[]`, `operator==` / `!=` con configuraciones escritas de distinta forma, `operator<<`, anillos y tablero en `buildMachine`, configuraciones inválidas y guardar/cargar con rechazo de archivos dañados. |
| `test_attack_log` | Bitácora: agregar entradas, leer la entrada *i* por acceso aleatorio, leer todo, índices fuera de rango y archivos dañados. |
| `cli_*` | El programa de consola de punta a punta: cifrar, descifrar, anillos y tablero, guardar y cargar, errores de entrada y un ataque completo. |

---

## Benchmark

```bash
cd build
./benchmark            # 3 repeticiones
./benchmark 5 out.csv  # 5 repeticiones, resultados en out.csv
```

El benchmark es **reproducible**: siempre usa el mismo corpus (*Don Quijote*), el mismo mensaje de 112 letras y la misma llave (`IV-II-V`, posiciones `QEV`, reflector `B`), sin ninguna parte aleatoria. Corre el ataque completo (60 órdenes × 17,576 posiciones, trigramas), mide con `std::chrono::steady_clock`, reporta la **mediana** de las repeticiones, verifica que cada corrida encuentre la llave correcta y guarda los resultados en `benchmark.csv`.

Resultado en un Intel Core i7-1165G7:

```
mode          threads    time (s)   speedup  efficiency   correct
-----------------------------------------------------------------
sequential          1       8.791      1.00     100.00%       yes
```

La versión paralela del ataque está en desarrollo; cuando esté lista, el benchmark agregará las filas con 2, 4 y 8 hilos y su *speedup* respecto a esta línea base.

---

## Cómo funciona

### La máquina

Cada letra se convierte en un número (`A = 0 … Z = 25`) y recorre este camino:

```
teclado → tablero → rotor derecho → rotor medio → rotor izquierdo → reflector
                                                                       │
foco    ← tablero ← rotor derecho ← rotor medio ← rotor izquierdo ←────┘
```

- `Component` es la clase base abstracta con `forward(c)` y `backward(c)`. Cada rotor se recorre de ida con `forward` y de regreso con `backward`.
- **Rotor:** `forward(c) = wrap(wiring[wrap(c + shift)] − shift)` con `shift = position − ring`.
- **Antes de cada tecla** avanzan los rotores (*double-stepping*):
  1. si el rotor medio está en su muesca → avanzan el medio y el izquierdo;
  2. si no, pero el derecho está en su muesca → avanza el medio;
  3. el derecho avanza siempre.
- El reflector une las letras en pares, así que **ninguna letra se cifra a sí misma**.
- `Configuration` guarda una llave completa (rotores, reflector, anillos, posiciones, tablero), la normaliza (`"qa, ze"` → `"AQ EZ"`) y arma la `Machine` con `buildMachine()`.

### El ataque

El atacante solo tiene el texto cifrado. Como cifrar = descifrar, prueba **todas** las llaves y se queda con las que producen el texto más parecido al español:

```
runTop(órdenes, N)                        60 órdenes de rotores (5·4·3)
 └─ searchOrderTop(orden, N)              arma la máquina una vez
      └─ para cada posición AAA … ZZZ     17,576 posiciones (26³)
           setPositions → encrypt → score → ¿entra al top N? → insertar en orden
```

**Puntuación (`Scorer`, clase abstracta):**

| Método | Pregunta | Necesita corpus |
|---|---|:---:|
| `IndexOfCoincidence` | ¿Qué tan disparejo es el reparto de letras? `Σ nᵢ(nᵢ−1) / n(n−1)`. Español ≈ 0.075, aleatorio ≈ 0.038. | No |
| `NGramScorer<N>` | ¿Sus n-gramas son comunes en español? Suma de `log10((count + 1) / (total + 26ᴺ))`, con suavizado de Laplace. | Sí |

**Dos fases (`runTwoPhase`):**
1. Se recorren las 1,054,560 llaves con el **índice de coincidencia**, que es más barato, y se guardan los mejores `--candidates` (200).
2. Esos candidatos se vuelven a calificar con **n-gramas** (`rescore`), que distinguen mejor el español, y se ordenan.

### Modelo del idioma (`FrequencyTable<N>`)

- Plantilla con un contador por cada n-grama posible (26ᴺ casillas en memoria dinámica). Cada n-grama se convierte en índice leyéndolo en **base 26**: `QUE = 16·26² + 20·26 + 4 = 11340`.
- `normalize` deja solo `A–Z`: pasa a mayúsculas, convierte `á é í ó ú ü ñ` (UTF-8) a su letra base y descarta lo demás.
- `train` cuenta los n-gramas con una ventana deslizante.

---

## Formatos de archivo

Los tres son binarios, empiezan con una firma de 4 bytes y se validan al leerse. Un archivo dañado lanza una excepción y no modifica nada.

**Modelo de n-gramas** (`model3.bin`, `FrequencyTable::save` / `load`):

```
"ENGM" (4 B) | N (int, 4 B) | total (8 B) | 26ᴺ contadores × 8 B
```

`load` valida la firma, `N`, el tamaño, que no haya contadores negativos y que su suma coincida con `total`. Carga primero en una tabla temporal (**garantía fuerte**), así que si falla la tabla original queda intacta.

**Configuración** (`clave.cfg`, `Configuration::save` / `load`): 35 bytes.

```
"ENGC" (4 B) | rotores (3 B, 1–5) | reflector (1 B) | anillos (3 B) | posiciones (3 B)
             | número de pares (1 B) | pares (20 B, relleno con ceros)
```

**Bitácora** (`bitacora.bin`, `AttackLog`): registros de **tamaño fijo** (95 B), lo que permite **acceso aleatorio**: la entrada *i* está en el byte `4 + i · 95` y se lee con `seekg` sin recorrer las anteriores.

```
"ENGL" (4 B) | registro 0 | registro 1 | …
registro = configuración (31 B) | método (32 B) | puntaje (8 B) | segundos (8 B)
         | hilos (4 B) | letras (4 B) | fecha Unix (8 B)
```

---

## Estructura del proyecto

```
.
├── CMakeLists.txt
├── include/
│   ├── Component.hpp        clase base abstracta: forward / backward
│   ├── Rotor.hpp            rotores I–V, posición, anillo, muesca, operator++
│   ├── Reflector.hpp        reflectores B y C
│   ├── Plugboard.hpp        tablero de clavijas (hasta 10 pares), operator[]
│   ├── Machine.hpp          compone los componentes y hace el stepping
│   ├── Configuration.hpp    llave completa, operator== / != / <<, guardar/cargar
│   ├── FrequencyTable.hpp   plantilla FrequencyTable<N> (memoria dinámica, persistencia)
│   ├── Scorer.hpp           Scorer, IndexOfCoincidence, NGramScorer<N>
│   ├── Attack.hpp           ataque por fuerza bruta, top-N y dos fases
│   ├── AttackLog.hpp        bitácora binaria de acceso aleatorio
│   └── errors.hpp           jerarquía de excepciones
├── src/
│   ├── Rotor.cpp  Reflector.cpp  Plugboard.cpp  Machine.cpp
│   ├── Configuration.cpp  Scorer.cpp  Attack.cpp  AttackLog.cpp
│   ├── main.cpp             programa de consola (comandos)
│   └── benchmark.cpp        benchmark del ataque
├── tests/                   una prueba por módulo (ctest)
└── data/
    ├── corpus_es.txt          corpus chico (pruebas rápidas)
    ├── corpus_quijote_es.txt  Don Quijote, Proyecto Gutenberg (demo y benchmark)
    └── mensaje_ejemplo.txt    mensaje de la demo
```

### Jerarquía de clases

```
Component (abstracta)              Scorer (abstracta)
 ├── Rotor                          ├── IndexOfCoincidence
 ├── Reflector                      └── NGramScorer<N>  ──usa──► FrequencyTable<N>
 └── Plugboard

std::runtime_error
 └── EnigmaError
      ├── InvalidConfigError    configuración o entrada inválida
      ├── CorruptCorpusError    corpus que no se puede leer o sin letras
      ├── CorruptModelError     modelo de n-gramas dañado o incompatible
      └── CorruptFileError      archivo de configuración o bitácora dañado
```

---

## Requisitos técnicos de la materia

| # | Requisito | Dónde |
|---|---|---|
| 1 | POO y polimorfismo (clase abstracta, virtuales, destructor virtual) | `Component` → `Rotor`, `Reflector`, `Plugboard`; `Scorer` → `IndexOfCoincidence`, `NGramScorer` (el programa elige el `Scorer` en tiempo de ejecución con `std::unique_ptr<Scorer>`) |
| 2 | Sobrecarga de ≥ 3 operadores, incluyendo `<<` | `Rotor::operator++`, `Configuration::operator==` / `!=`, `operator<<(ostream&, Configuration)`, `Plugboard::operator[]` |
| 3 | Memoria dinámica encapsulada (RAII, regla de tres), 0 fugas con ASan | `FrequencyTable<N>`: `new[]` / `delete[]`, constructor de copia y `operator=` |
| 4 | Plantilla propia | `FrequencyTable<N>`, `NGramScorer<N>` |
| 5 | Jerarquía propia de excepciones; no se cae ante entradas inválidas | `include/errors.hpp`; `main` atrapa `EnigmaError` y termina con un mensaje |
| 6 | Persistencia en archivo binario / de acceso aleatorio | modelo de n-gramas, configuraciones y bitácora (`AttackLog::read` con `seekg`) |
| 7 | Concurrencia con sincronización | En desarrollo: versión paralela del ataque |
| 8 | Benchmark reproducible con `chrono` | `src/benchmark.cpp` (línea base secuencial) |
| 9 | Git, CMake, README | este repositorio |

El reporte técnico de la entrega indica el archivo y la línea exactos de cada requisito.

---

## Alcance y limitaciones

- Solo **Enigma I / M3**. No incluye la M4 naval, Uhr ni el reflector reconfigurable.
- El ataque supone **anillos en `AAA` y tablero vacío**. Con tablero falla: un mensaje de 112 letras con solo 3 pares ya no se recupera. Resolver el tablero con una **heurística voraz** (probar los 325 pares posibles, quedarse con el que más mejora el puntaje y repetir) queda como **trabajo futuro**.
- Con mensajes muy cortos la llave correcta puede no destacar sobre las incorrectas y el ataque puede equivocarse.
- El reflector no se busca: se supone B, o el que se indique con `--reflector`.
- Sin interfaz gráfica, red ni GPU.

El corpus *Don Quijote de la Mancha* proviene del [Proyecto Gutenberg](https://www.gutenberg.org/) y es de dominio público.
