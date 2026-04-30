cmake_minimum_required(VERSION 3.20)
project(Egervari)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Отключаем модули явно
add_compile_options(-fno-modules)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DLOCALE_RUSSIAN")

add_executable(Egervari main.cpp
        egervary.h
        egervary.cpp)
