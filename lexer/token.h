//
// Created by kovarik on 12/7/26.
//

#ifndef COMPILER_TOKEN_H
#define COMPILER_TOKEN_H
#ifndef TOKEN_H_INCLUDED
#define TOKEN_H_INCLUDED

typedef enum {
    // Data types
    TOK_TYPE_INT,
    TOK_TYPE_UINT,
    TOK_TYPE_INT_8,
    TOK_TYPE_INT_16,
    TOK_TYPE_INT_32,
    TOK_TYPE_FLOAT,
    TOK_TYPE_CHAR,
    TOK_TYPE_CHAR_ARRAY,
    TOK_TYPE_BOOL,

    // Keywords
    TOK_TYPE_IF,
    TOK_TYPE_ELSE,
    TOK_TYPE_WHILE,
    TOK_TYPE_SKIP,          // continue equivalent
    TOK_TYPE_STOP,          // break equivalent
    TOK_TYPE_RETURN,
    TOK_TYPE_PRINT,
    TOK_TYPE_TRUE,
    TOK_TYPE_FALSE,

    // Identifiers and literals
    TOK_TYPE_IDENTIFIER,
    TOK_TYPE_INT_LIT,
    TOK_TYPE_FLOAT_LIT,
    TOK_TYPE_CHAR_LIT,
    TOK_TYPE_STRING_LIT,

    // Arithmetic and assignment operators
    TOK_TYPE_ARROW,         // ->
    TOK_TYPE_PLUS,
    TOK_TYPE_MINUS,
    TOK_TYPE_MULTIPLY,
    TOK_TYPE_DIVIDE,
    TOK_TYPE_MODULO,

    // Comparison operators
    TOK_TYPE_EQ,
    TOK_TYPE_NEQ,
    TOK_TYPE_LT,
    TOK_TYPE_GT,
    TOK_TYPE_LTE,
    TOK_TYPE_GTE,

    // Logical and bitwise operators
    TOK_TYPE_AND,
    TOK_TYPE_OR,
    TOK_TYPE_NOT,
    TOK_TYPE_BIT_AND,
    TOK_TYPE_BIT_OR,

    // Delimiters
    TOK_TYPE_COLON,
    TOK_TYPE_SEMICOLON,
    TOK_TYPE_COMMA,
    TOK_TYPE_LPAREN,
    TOK_TYPE_RPAREN,
    TOK_TYPE_LBRACE,
    TOK_TYPE_RBRACE,
    TOK_TYPE_LBRACKET,
    TOK_TYPE_RBRACKET,

    // Special tokens
    TOK_TYPE_EOF,
    TOK_TYPE_UNKNOWN
} tokenType_t;

typedef struct {
    tokenType_t type;
    char *lexeme;
    int int_val;
    double float_val;
    int line;
} token_t;

// Dynamic array for storing scanned tokens
typedef struct {
    token_t *tokens;
    int count;
    int capacity;
} tokenList_t;

#endif
#endif //COMPILER_TOKEN_H
