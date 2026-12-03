cmake_minimum_required(VERSION 3.16)
project(enigma LANGUAGES CXX)

# El ataque prueba ~1 millón de configuraciones: sin optimizar es ~10 veces
# más lento. Si no se pide otro tipo de build, se compila en Release.
if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-Wall -Wextra)

# Biblioteca con las clases de la máquina: se compila una sola vez
# y la usan tanto el programa como las pruebas.
add_library(enigma_core STATIC
	src/Rotor.cpp
	src/Reflector.cpp
	src/Plugboard.cpp
	src/Machine.cpp
	src/Scorer.cpp
	src/Attack.cpp
)
target_include_directories(enigma_core PUBLIC include)

add_executable(enigma src/main.cpp)
target_link_libraries(enigma PRIVATE enigma_core)

# Pruebas: cada una es un programa con su propio main.
enable_testing()

foreach(test_name test_rotor_single test_rotor_wiring test_rotor_position test_machine test_frequency_table test_attack)
	add_executable(${test_name} tests/${test_name}.cpp)
	target_link_libraries(${test_name} PRIVATE enigma_core)
	add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()

# Las pruebas que leen el corpus reciben la ruta absoluta de data/
# (ctest las corre desde build/, así que una ruta relativa no serviría).
foreach(test_name test_frequency_table test_attack)
	target_compile_definitions(${test_name} PRIVATE
		ENIGMA_DATA_DIR="${CMAKE_SOURCE_DIR}/data")
endforeach()

