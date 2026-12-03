cmake_minimum_required(VERSION 3.16)
project(enigma LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-Wall -Wextra)

add_library(enigma_core STATIC
	src/Rotor.cpp
	src/Reflector.cpp
	src/Plugboard.cpp
	src/Machine.cpp
	src/Scorer.cpp
	src/Attack.cpp
	src/Configuration.cpp
	src/AttackLog.cpp
)
target_include_directories(enigma_core PUBLIC include)

add_executable(enigma src/main.cpp)
target_link_libraries(enigma PRIVATE enigma_core)

add_executable(benchmark src/benchmark.cpp)
target_link_libraries(benchmark PRIVATE enigma_core)

enable_testing()

foreach(test_name test_rotor_single test_rotor_wiring test_rotor_position test_machine test_frequency_table test_attack test_configuration test_attack_log)
	add_executable(${test_name} tests/${test_name}.cpp)
	target_link_libraries(${test_name} PRIVATE enigma_core)
	add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()

foreach(test_name test_frequency_table test_attack benchmark)
	target_compile_definitions(${test_name} PRIVATE
		ENIGMA_DATA_DIR="${CMAKE_SOURCE_DIR}/data")
endforeach()

add_test(NAME cli_encrypt COMMAND enigma cifrar --rotors I-II-III --positions AAA --text AAAAA)
set_tests_properties(cli_encrypt PROPERTIES PASS_REGULAR_EXPRESSION "Cifrado: BDZGO")

add_test(NAME cli_decrypt COMMAND enigma descifrar --text BDZGO)
set_tests_properties(cli_decrypt PROPERTIES PASS_REGULAR_EXPRESSION "Descifrado: AAAAA")

add_test(NAME cli_rings_plugboard COMMAND enigma cifrar --rotors IV-II-V --reflector C --rings BUL --positions QEV --plugboard "aq ez" --text "Hola mundo")
set_tests_properties(cli_rings_plugboard PROPERTIES PASS_REGULAR_EXPRESSION "IV-II-V \\| reflector C \\| rings BUL \\| positions QEV \\| plugboard AQ EZ")

add_test(NAME cli_save COMMAND enigma guardar --rotors IV-II-V --positions QEV --plugboard "QA" --out cli_test.cfg)
set_tests_properties(cli_save PROPERTIES FIXTURES_SETUP cli_config PASS_REGULAR_EXPRESSION "guardada en cli_test.cfg")

add_test(NAME cli_load COMMAND enigma cargar --config cli_test.cfg)
set_tests_properties(cli_load PROPERTIES FIXTURES_REQUIRED cli_config PASS_REGULAR_EXPRESSION "IV-II-V \\| reflector B \\| rings AAA \\| positions QEV \\| plugboard AQ")

add_test(NAME cli_invalid_rotors COMMAND enigma cifrar --rotors I-I-III --text A)
set_tests_properties(cli_invalid_rotors PROPERTIES PASS_REGULAR_EXPRESSION "Error: Invalid configuration: A rotor cannot be used twice")

add_test(NAME cli_unknown_command COMMAND enigma volar)
set_tests_properties(cli_unknown_command PROPERTIES PASS_REGULAR_EXPRESSION "unknown command")

add_test(NAME cli_missing_config COMMAND enigma cargar --config no_existe.cfg)
set_tests_properties(cli_missing_config PROPERTIES PASS_REGULAR_EXPRESSION "Error: Corrupt file: cannot open no_existe.cfg")

add_test(NAME cli_attack_ioc COMMAND enigma atacar --scorer ioc --top 3 --log cli_test_log.bin --text "HXCXJUVHXJYHZVGVCCQEWHYCDMKYXFKJBIHIXHDVOTKPGYHSTGTJRFTIXQHTPJJRKVLDQXDWLXTNPMQFYVNVXNSPYMLBAPTYLGPZEXSOTWVXFXDH")
set_tests_properties(cli_attack_ioc PROPERTIES PASS_REGULAR_EXPRESSION "Mejor configuracion: IV-II-V \\| reflector B \\| rings AAA \\| positions QEV")
