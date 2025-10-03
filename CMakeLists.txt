cmake_minimum_required(VERSION 3.15)
project(PersonaCompiler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(persona_compiler src/persona_compiler.cpp)

# On Windows, ensure UTF-8 source/console
if (MSVC)
  add_definitions(-D_CRT_SECURE_NO_WARNINGS)
endif()
