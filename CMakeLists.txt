cmake_minimum_required(VERSION 4.2)
project(compiler C)

set(CMAKE_C_STANDARD 11)

add_executable(compiler
        main.c
        lexer.c
        lexer.h)
