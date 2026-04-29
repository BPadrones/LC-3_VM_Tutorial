cmake_minimum_required(VERSION 3.15...4.1)

project(VM LANGUAGES C)

set(VMSRC VM.c VMfunctions.h VMfunctions.c)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -g")

add_executable(VM ${VMSRC})
