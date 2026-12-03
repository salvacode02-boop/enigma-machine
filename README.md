# EnigmaCrack

Emulador de la máquina **Enigma I / M3** en C++ y **ataque criptoanalítico** que recupera la llave de un mensaje cifrado **sin conocerla**: prueba por fuerza bruta todos los órdenes de rotores y posiciones iniciales, y califica cada descifrado según qué tanto se parece al español. El ataque se paraleliza con hilos.

Proyecto final de **COM 0060 — Programación Avanzada**.

---

## Contenido

- [Qué hace](#qué-hace)
- [Requisitos](#requisitos)
- [Compilar](#compilar)
- [Uso](#uso)
- [Pruebas](#pruebas)
- [Benchmark](#benchmark-secuencial-vs-concurrente)
- [Cómo funciona](#cómo-funciona)
- [Estructura del proyecto](#estructura-del-proyecto)
- [Requisitos técnicos de la materia](#requisitos-técnicos-de-la-materia)
- [Alcance y limitaciones](#alcance-y-limitaciones)

---

## Qué hace

- **Máquina Enigma configurable:** 5 rotores históricos (I–V) con sus muescas reales, reflectores B y C, anillos (*Ringstellung*), posiciones iniciales y tablero de clavijas con hasta 10 pares.
- **Avance de rotores con *double-stepping***, verificado contra mensajes de prueba conocidos.
- **Cifrar = descifrar:** el reflector hace el circuito simétrico, así que descifrar es volver a cifrar con la misma configuración inicial.
- **Modelo del idioma:** cuenta los trigramas de un corpus en español (*Don Quijote*) y lo guarda/carga en un archivo binario.
- **Dos métodos de puntuación:** índice de coincidencia y log-probabilidad de trigramas.
- **Ataque por fuerza bruta:** 60 órdenes de rotores × 17,576 posiciones = **1,054,560 llaves**.
- **Ataque paralelo** con `std::thread`, `std::atomic` y `std::mutex`, y un **benchmark** que mide el *speedup*.

---

## Requisitos

| Herramienta | Versión probada |
|---|---|
| CMake | ≥ 3.16 (probado con 3.22) |
| Compilador C++17 | g++ 11.4 |
| Sistema | Linux (usa `pthread` para los hilos) |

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

### Programa interactivo

```bash
./build/enigma
```

1. Pide pares de letras para el tablero (por ejemplo `A Q`). Se termina con `0 0` o al llegar a 10 pares. Los pares inválidos (letra repetida, letra consigo misma, caracteres que no son letras) se rechazan con un mensaje y se puede seguir.
2. Pide el mensaje a cifrar.
3. Lo cifra con rotores **I-II-III**, reflector **B**, posiciones **AAA**, y lo vuelve a descifrar para mostrar que se recupera el original.

```
Ingrese el par de letras: A Q
Ingrese el par de letras: 0 0
Plugboard map: QBCDEFGHIJKLMNOPARSTUVWXYZ
Ingrese el mensaje a cifrar: hola mundo
Mensaje:    hola mundo
Cifrado:    IIBIHPRUM
Descifrado: HOLAMUNDO
```

---

## Pruebas

```bash
ctest --test-dir build --output-on-failure
```

Para ver la salida completa de una sola prueba:

```bash
./build/test_attack
# o bien
ctest --test-dir build -R test_attack -V
```

| Prueba | Qué verifica |
|---|---|
| `test_rotor_single` | Un cable del rotor I: `A → E` y regreso. |
| `test_rotor_wiring` | Las 26 conexiones del rotor I, ida y vuelta. |
| `test_rotor_position` | El efecto de la posición del rotor sobre el cifrado. |
| `test_machine` | Vectores conocidos (`AAAAA → BDZGO`), *double-stepping* (`ADU → ADV → AEW → BFX`), descifrado, que ninguna letra se cifre a sí misma y el manejo de configuraciones inválidas. |
| `test_frequency_table` | Índice en base 26, conteo, regla de tres (copia y asignación), normalización con acentos UTF-8, entrenamiento, guardar/cargar en binario y rechazo de archivos corruptos sin modificar la tabla. |
| `test_attack` | Índice de coincidencia, puntuación por trigramas, polimorfismo de `Scorer`, los 60 órdenes, recuperación de la llave `IV-II-V` en `QEV`, que el ataque paralelo dé el mismo resultado que el secuencial con 1, 2, 3, 4 y 8 hilos, y propagación de excepciones desde un hilo. |

---

## Benchmark: secuencial vs concurrente

```bash
cd build
./benchmark            # 3 repeticiones por configuración
./benchmark 5 out.csv  # 5 repeticiones, resultados en out.csv
```

El benchmark es **reproducible**: siempre usa el mismo corpus (*Don Quijote*), el mismo mensaje de 112 letras y la misma llave (`IV-II-V`, posiciones `QEV`, reflector `B`). Corre el ataque completo (60 órdenes) en secuencial y con 1, 2, 4 y 8 hilos, mide con `std::chrono::steady_clock`, reporta la **mediana** de las repeticiones, verifica que cada corrida encuentre la llave correcta y guarda los resultados en `benchmark.csv`.

Resultados en un Intel Core i7-1165G7 (4 núcleos físicos, 8 hilos de hardware), 3 repeticiones:

| Modo | Hilos | Tiempo (s) | Speedup | Eficiencia | Llave correcta |
|---|---:|---:|---:|---:|:---:|
| secuencial | 1 | 7.50 | 1.00 | 100 % | ✔ |
| paralelo | 1 | 7.79 | 0.96 | 96 % | ✔ |
| paralelo | 2 | 4.08 | 1.84 | 92 % | ✔ |
| paralelo | 4 | 2.98 | 2.51 | 63 % | ✔ |
| paralelo | 8 | 2.19 | 3.43 | 43 % | ✔ |

*Speedup* = tiempo secuencial / tiempo paralelo. *Eficiencia* = speedup / hilos.

**¿Por qué no escala de forma lineal?**
- El procesador tiene **4 núcleos físicos**; los hilos 5 a 8 comparten núcleo con otros (*hyperthreading*).
- Con más núcleos activos, el procesador **baja su frecuencia turbo**.
- 60 órdenes entre 8 hilos no se reparten exacto (7.5 por hilo): al final algunos hilos esperan.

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
- El reflector une las letras en pares, así que **ninguna letra se cifra a sí misma**. Esa es la debilidad que aprovecha el ataque.

### El ataque

El atacante solo tiene el texto cifrado. Como cifrar = descifrar, prueba **todas** las llaves y se queda con la que produce el texto más parecido al español:

```
run()                                   60 órdenes de rotores (5·4·3)
 └─ searchOrder(orden)                  arma la máquina una vez
      └─ para cada posición AAA … ZZZ   17,576 posiciones (26³)
           setPositions → encrypt → score → ¿mejor que el mejor? → guardar
```

**Puntuación (`Scorer`, clase abstracta):**

| Método | Pregunta | Necesita corpus |
|---|---|:---:|
| `IndexOfCoincidence` | ¿Qué tan disparejo es el reparto de letras? `Σ nᵢ(nᵢ−1) / n(n−1)`. Español ≈ 0.075, aleatorio ≈ 0.038. | No |
| `NGramScorer<N>` | ¿Sus n-gramas son comunes en español? Suma de `log10((count + 1) / (total + 26ᴺ))`, con suavizado de Laplace. | Sí |

**Versión paralela (`runParallel`):** los 60 órdenes son independientes entre sí. Cada hilo toma el siguiente orden de un contador `std::atomic` (reparto dinámico) y actualiza el mejor resultado bajo un `std::mutex`. Los empates se resuelven por índice de orden, así que el resultado es el mismo con cualquier número de hilos. Si un hilo lanza una excepción, se captura con `std::exception_ptr` y se relanza en el hilo principal.

### Modelo del idioma (`FrequencyTable<N>`)

- Plantilla con un contador por cada n-grama posible (26ᴺ casillas en memoria dinámica). Cada n-grama se convierte en índice leyéndolo en **base 26**: `QUE = 16·26² + 20·26 + 4 = 11340`.
- `normalize` deja solo `A–Z`: pasa a mayúsculas, convierte `á é í ó ú ü ñ` (UTF-8) a su letra base y descarta lo demás.
- `train` cuenta los n-gramas con una ventana deslizante.
- **Formato binario de `save` / `load`:**

```
"ENGM" (4 B) | N (int, 4 B) | total (8 B) | 26ᴺ contadores × 8 B
```

  `load` valida la firma, `N`, el tamaño del archivo, que no haya contadores negativos y que su suma coincida con `total`. Carga primero en una tabla temporal (**garantía fuerte**): si el archivo está dañado lanza `CorruptModelError` y la tabla original queda intacta.

---

## Estructura del proyecto

```
.
├── CMakeLists.txt
├── include/
│   ├── Component.hpp        clase base abstracta: forward / backward
│   ├── Rotor.hpp            rotores I–V, posición, anillo, muesca, operator++
│   ├── Reflector.hpp        reflectores B y C
│   ├── Plugboard.hpp        tablero de clavijas (hasta 10 pares)
│   ├── Machine.hpp          compone los componentes y hace el stepping
│   ├── FrequencyTable.hpp   plantilla FrequencyTable<N> (memoria dinámica, persistencia)
│   ├── Scorer.hpp           Scorer, IndexOfCoincidence, NGramScorer<N>
│   ├── Attack.hpp           ataque secuencial y paralelo
│   └── errors.hpp           jerarquía de excepciones
├── src/
│   ├── Rotor.cpp  Reflector.cpp  Plugboard.cpp  Machine.cpp
│   ├── Scorer.cpp  Attack.cpp
│   ├── main.cpp             programa interactivo
│   └── benchmark.cpp        benchmark secuencial vs concurrente
├── tests/                   una prueba por módulo (ctest)
└── data/
    ├── corpus_es.txt          corpus chico (pruebas rápidas)
    └── corpus_quijote_es.txt  Don Quijote, Proyecto Gutenberg (benchmark)
```

### Jerarquía de clases

```
Component (abstracta)              Scorer (abstracta)
 ├── Rotor                          ├── IndexOfCoincidence
 ├── Reflector                      └── NGramScorer<N>  ──usa──► FrequencyTable<N>
 └── Plugboard

std::runtime_error
 └── EnigmaError
      ├── InvalidConfigError    configuración inválida (rotor, par, posición…)
      ├── CorruptCorpusError    corpus que no se puede leer o sin letras
      └── CorruptModelError     modelo binario dañado o incompatible
```

---

## Requisitos técnicos de la materia

| # | Requisito | Dónde |
|---|---|---|
| 1 | POO y polimorfismo (clase abstracta, virtuales, destructor virtual) | `Component` → `Rotor`, `Reflector`, `Plugboard`; `Scorer` → `IndexOfCoincidence`, `NGramScorer` |
| 2 | Sobrecarga de operadores | `Rotor::operator++` |
| 3 | Memoria dinámica encapsulada (RAII, regla de tres), 0 fugas con ASan | `FrequencyTable<N>`: `new[]`/`delete[]`, constructor de copia y `operator=` |
| 4 | Plantilla propia | `FrequencyTable<N>`, `NGramScorer<N>` |
| 5 | Jerarquía propia de excepciones | `include/errors.hpp` |
| 6 | Persistencia en archivo binario | `FrequencyTable::save` / `load` |
| 7 | Concurrencia con sincronización | `Attack::runParallel` (`std::thread`, `std::atomic`, `std::mutex`) |
| 8 | Benchmark reproducible con `chrono` | `src/benchmark.cpp` |
| 9 | Git, CMake, README | este repositorio |

El reporte técnico de la entrega indica el archivo y la línea exactos de cada requisito.

---

## Alcance y limitaciones

- Solo **Enigma I / M3**. No incluye la M4 naval, Uhr ni el reflector reconfigurable.
- El ataque supone **anillos en `AAA` y tablero vacío**. Con tablero, el espacio de llaves crece demasiado para la fuerza bruta. Resolver el tablero con una heurística voraz queda como trabajo futuro.
- Con mensajes muy cortos la llave correcta puede no destacar sobre las incorrectas y el ataque puede equivocarse.
- Sin interfaz gráfica, red ni GPU.

El corpus *Don Quijote de la Mancha* proviene del [Proyecto Gutenberg](https://www.gutenberg.org/) y es de dominio público.
