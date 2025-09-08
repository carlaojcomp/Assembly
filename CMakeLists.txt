cmake_minimum_required(VERSION 3.31)
project(Interface C CXX ASM)

set(CMAKE_CXX_STANDARD 20)

enable_language(ASM)
set(SOURCES
       main.cpp
        mouse.c
        mArduino.cpp
)
add_executable(Interface ${SOURCES})
# Caso seu assembly defina _start e não use libc, evite vincular runtime C padrão:
# target_link_options(Interface PRIVATE -nostartfiles -no-pie)
# target_compile_options(Interface PRIVATE -no-pie)

# Se quiser usar sintaxe intel no GAS:
target_compile_options(Interface PRIVATE -masm=intel)
target_compile_options(Interface PRIVATE )
target_link_options(Interface PRIVATE )

