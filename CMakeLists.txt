cmake_minimum_required(VERSION 4.2)
project(compiler C)

set(CMAKE_C_STANDARD 11)

add_executable(compiler
        main.c
        lexer/lexer.c
        lexer/lexer.h
        parser/ast.c
        parser/ast.h
        parser/parser.c
        parser/parser.h)
