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

enable_testing()

foreach(test_name test_rotor_single test_rotor_wiring test_rotor_position test_machine test_frequency_table test_attack test_configuration test_attack_log)
	add_executable(${test_name} tests/${test_name}.cpp)
	target_link_libraries(${test_name} PRIVATE enigma_core)
	add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()

foreach(test_name test_frequency_table test_attack)
	target_compile_definitions(${test_name} PRIVATE
		ENIGMA_DATA_DIR="${CMAKE_SOURCE_DIR}/data")
endforeach()
