cmake_minimum_required(VERSION 3.16)
project(enigma LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-Wall -Wextra)

add_executable(enigma
	src/main.cpp
)

target_include_directories(enigma PRIVATE include)
