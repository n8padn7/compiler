//
// Created by kubik on 29.11.2026.
//
#include <stdio.h>
#include "lexer.h"

Lexer lexer_init(const char *source) {
    Lexer lexer;
    lexer.source = source;
    lexer.pos = 0;
    return lexer;
}

static Token make_token(Tokentype type, int value) {
    Token token;
    token.type = type;
    token.value = value;
    return token;
}

inline Token lexer_next_token(Lexer *lexer) {
    while (lexer->source[lexer->pos] == ' '|| lexer->source[lexer->pos] == '\t'|| lexer->source[lexer->pos] == '\n'|| lexer->source[lexer->pos] == '\r') {
        lexer->pos++;
    }

    char c = lexer->source[lexer->pos];

    if (c >= '0' && c <= '9') {
        int value =  0;
        while (lexer->source[lexer->pos] >= '0' && lexer->source[lexer->pos] <= '9') {
            int digit = lexer->source[lexer->pos] - '0';
            value = value * 10 + digit;
            lexer->pos++;
        }
        return make_token(TOK_INT, value);
    }

   //Token Read
    switch (c) {
        case '\0':
            return make_token(TOK_E0F, 0);
        case '+':
            lexer->pos++;
            return make_token(TOK_PLUS, '+');
        case '-':
            lexer->pos++;
            return make_token(TOK_MINUS, '-');
        case '*':
            lexer->pos++;
            return make_token(TOK_STAR, '*');
        case '/':
            lexer->pos++;
            return make_token(TOK_SLASH, '/');
        case '%':
            lexer->pos++;
            return make_token(TOK_PERCENT, '%');
        default:
            lexer->pos++;
            return make_token(TOK_INVALID, c);
    }




}

