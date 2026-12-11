#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"

typedef struct write_stmt {
    int fd;
    const token_t *string;
    size_t count;
    struct write_stmt *next;
} write_stmt_t;

typedef struct ast {
    const token_t *token;
    struct ast *left;
    struct ast *right;
    /* For main, left holds the optional return expression. */
    write_stmt_t *writes;
} ast_t;

/* The tree borrows its tokens. Free it before freeing the token list. */
ast_t *parser_parse(const token_t *tokens);
void ast_free(ast_t *tree);

#endif
