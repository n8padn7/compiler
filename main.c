#include "stdio.h"
#include "lexer/lexer.h"

static const char *token_type_name(Tokentype type) {
    switch (type) {
        case TOK_INT:     return "TOK_INT";
        case TOK_PLUS:    return "TOK_PLUS";
        case TOK_MINUS:   return "TOK_MINUS";
        case TOK_STAR:    return "TOK_STAR";
        case TOK_SLASH:   return "TOK_SLASH";
        case TOK_PERCENT: return "TOK_PERCENT";
        case TOK_E0F:     return "TOK_EOF";
        case TOK_INVALID: return "TOK_INVALID";
        default:          return "UNKNOWN";
    }
}

int main(void) {
    const char *expr = "5 * 34 * 5 % 2 - 1";

    FILE *out = fopen("tokens.txt", "w");
    if (out == NULL) {
        perror("Nepodarilo se otevrit tokens.txt");
        return 1;
    }

    Lexer lexer = lexer_init(expr);
    Token tok;

    do {
        tok = lexer_next_token(&lexer);
        if (tok.type == TOK_INT) {
            printf("%s (%d)\n", token_type_name(tok.type), tok.value);
            fprintf(out, "%s (%d)\n", token_type_name(tok.type), tok.value);
        } else {
            printf("%s\n", token_type_name(tok.type));
            fprintf(out, "%s\n", token_type_name(tok.type));
        }
    } while (tok.type != TOK_E0F);

    fclose(out);
    printf("Hotovo, zapsano do tokens.txt\n");
    return 0;


}