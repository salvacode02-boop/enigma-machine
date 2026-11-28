cmake_minimum_required(VERSION 3.16)
project(enigma LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-Wall -Wextra)

add_executable(enigma
	src/main.cpp
	src/Rotor.cpp
)
add_executable(test_single_rotor
	tests/test_rotor_single.cpp
	src/Rotor.cpp
)
add_executable(test_wiring_rotor
	tests/test_rotor_wiring.cpp
	src/Rotor.cpp
)



target_include_directories(enigma PRIVATE include)
target_include_directories(test_single_rotor PRIVATE include)
target_include_directories(test_wiring_rotor PRIVATE include)
