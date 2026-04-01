cmake_minimum_required(VERSION 3.20)
project(minidocker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED true)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(minidocker
	src/main.cpp
	src/container.cpp
	src/namespaces.cpp
	src/cgroups.cpp
	src/filesystem.cpp
)

target_include_directories(minidocker PRIVATE include)
