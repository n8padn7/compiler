
#ifndef LEXER_H
#define LEXER_H

typedef enum {
    TOK_INT,
    TOK_PLUS,
    TOK_MINUS,
    TOK_STAR,
    TOK_SLASH,
    TOK_PERCENT,
    TOK_E0F,
    TOK_INVALID
}Tokentype;


typedef struct {
    Tokentype type;
    int value; //help with asciitable
}Token;

typedef struct {
    const char *source;
    int pos;
} Lexer;

Lexer lexer_init(const char *source);
Token lexer_next_token(Lexer *lexer);




#endif
