cmake_minimum_required(VERSION 4.0.2)
project(compiler C)

set(CMAKE_C_STANDARD 11)

add_executable(compiler
        main.c
        lexer/lexer.c
        lexer/lexer.h
        parser/ast.c
        parser/ast.h
        parser/parser.c
        parser/parser.h
        semantic/codegen.c
        semantic/codegen.h
        semantic/semantic.c
        semantic/semantic.h
        vm/bytecode.c
        vm/bytecode.h
        vm/vm.c
        vm/vm.h
        semantic/symtable.c
        semantic/symtable.h
        lexer/token.h
        lexer/error.c
        lexer/error.h
)
target_include_directories(compiler PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})