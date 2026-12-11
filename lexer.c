#include "lexer.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void lexer_free(token_t *list)
{
    while (list) {
        token_t *next = list->next;
        free(list->lexeme);
        free(list);
        list = next;
    }
}

token_t *lexer_parse(const char *source)
{
    token_t *head = NULL;
    token_t **tail = &head;

    while (*source) {
        const char *start = source;
        unsigned char c = *source++;
        token_type_t type;

        if (isspace(c))
            continue;
        if (isdigit(c)) {
            type = NUMBER;
            while (isdigit((unsigned char)*source))
                source++;
        } else if (isalpha(c) || c == '_') {
            type = WORD;
            while (isalnum((unsigned char)*source) || *source == '_')
                source++;
        } else if (c == '"') {
            type = STRING;
            while (*source && *source != '"' && *source != '\n') {
                if (*source == '\\') {
                    source++;
                    if (!*source || !strchr("nrt0\\\"", *source)) {
                        fprintf(stderr, "Invalid string escape\n");
                        lexer_free(head);
                        return NULL;
                    }
                }
                source++;
            }
            if (*source != '"') {
                fprintf(stderr, "Unterminated string\n");
                lexer_free(head);
                return NULL;
            }
            source++;
        } else {
            switch (c) {
            case '{': type = LBRACE; break;
            case '}': type = RBRACE; break;
            case ',': type = COMMA; break;
            case ';': type = SEMI; break;
            case '+': type = PLUS; break;
            case '-': type = MINUS; break;
            case '*': type = STAR; break;
            case '/': type = SLASH; break;
            case '(': type = LPAREN; break;
            case ')': type = RPAREN; break;
            default:
                fprintf(stderr, "Unexpected character '%c'\n", c);
                lexer_free(head);
                return NULL;
            }
        }

        size_t len = source - start;
        token_t *token = malloc(sizeof *token);
        if (!token)
            goto failed;
        token->lexeme = malloc(len + 1);
        if (!token->lexeme) {
            free(token);
            goto failed;
        }
        if (type == STRING) {
            len = 0;
            for (const char *p = start + 1; p < source - 1; p++) {
                char ch = *p;
                if (ch == '\\') {
                    ch = *++p;
                    switch (ch) {
                    case 'n': ch = '\n'; break;
                    case 't': ch = '\t'; break;
                    case 'r': ch = '\r'; break;
                    case '0': ch = '\0'; break;
                    }
                }
                token->lexeme[len++] = ch;
            }
        } else {
            memcpy(token->lexeme, start, len);
        }
        token->length = len;
        token->lexeme[len] = '\0';
        token->ty = type;
        token->next = NULL;
        *tail = token;
        tail = &token->next;
    }
    if (!head)
        fprintf(stderr, "Expected an expression\n");
    return head;

failed:
    fprintf(stderr, "Out of memory\n");
    lexer_free(head);
    return NULL;
}
