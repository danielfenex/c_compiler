#ifndef LEXER_H
#define LEXER_H

#include <stddef.h>

typedef enum token_type{
	NUMBER,
	PLUS,
	MINUS,
	STAR,
	SLASH,
	LPAREN,
	RPAREN,
	LBRACE, RBRACE, COMMA, SEMI, WORD, STRING,
} token_type_t;

typedef struct token {
	token_type_t ty;
	char *lexeme;
	size_t length;
	struct token *next;
} token_t;

token_t *lexer_parse(const char *source);
void lexer_free(token_t *list);

#endif
