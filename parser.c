#include "parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <errno.h>

static ast_t *expression(const token_t **current);

void ast_free(ast_t *tree)
{
    if (!tree)
        return;
    ast_free(tree->left);
    ast_free(tree->right);
    while (tree->writes) {
        write_stmt_t *stmt = tree->writes;
        tree->writes = stmt->next;
        free(stmt);
    }
    free(tree);
}

static ast_t *node(const token_t *token, ast_t *left, ast_t *right)
{
    ast_t *tree = malloc(sizeof *tree);
    if (!tree) {
        fprintf(stderr, "Out of memory\n");
        ast_free(left);
        ast_free(right);
        return NULL;
    }
    *tree = (ast_t){token, left, right, NULL};
    return tree;
}

/* factor = NUMBER | '(' expression ')' */
static ast_t *factor(const token_t **current)
{
    const token_t *token = *current;
    if (token && token->ty == NUMBER) {
        *current = token->next;
        return node(token, NULL, NULL);
    }
    if (token && token->ty == LPAREN) {
        *current = token->next;
        ast_t *tree = expression(current);
        if (!tree)
            return NULL;
        if (!*current || (*current)->ty != RPAREN) {
            fprintf(stderr, "Expected ')'\n");
            ast_free(tree);
            return NULL;
        }
        *current = (*current)->next;
        return tree;
    }
    fprintf(stderr, "Expected a number or '(' before %s\n",
            token ? token->lexeme : "end of input");
    return NULL;
}

/* term = factor (('*' | '/') factor)* */
static ast_t *term(const token_t **current)
{
    ast_t *left = factor(current);
    while (left && *current && ((*current)->ty == STAR || (*current)->ty == SLASH)) {
        const token_t *op = *current;
        *current = op->next;
        ast_t *right = factor(current);
        if (!right) {
            ast_free(left);
            return NULL;
        }
        left = node(op, left, right);
    }
    return left;
}

/* expression = term (('+' | '-') term)* */
static ast_t *expression(const token_t **current)
{
    ast_t *left = term(current);
    while (left && *current && ((*current)->ty == PLUS || (*current)->ty == MINUS)) {
        const token_t *op = *current;
        *current = op->next;
        ast_t *right = term(current);
        if (!right) {
            ast_free(left);
            return NULL;
        }
        left = node(op, left, right);
    }
    return left;
}

static int word(const token_t *t, const char *name)
{
    return t && t->ty == WORD && strcmp(t->lexeme, name) == 0;
}

static int take(const token_t **t, token_type_t type)
{
    if (!*t || (*t)->ty != type)
        return 0;
    *t = (*t)->next;
    return 1;
}

/* write(decimal_fd, string_literal, decimal_count); */
static int parse_write(const token_t **t, write_stmt_t *stmt)
{
    *t = (*t)->next;
    if (!take(t, LPAREN) || !*t || (*t)->ty != NUMBER)
        return 0;
    errno = 0;
    unsigned long fd = strtoul((*t)->lexeme, NULL, 10);
    if (errno || fd > INT_MAX)
        return 0;
    stmt->fd = (int)fd;
    *t = (*t)->next;
    if (!take(t, COMMA))
        return 0;
    stmt->string = *t;
    if (!take(t, STRING) || !take(t, COMMA) || !*t || (*t)->ty != NUMBER)
        return 0;
    unsigned long count = strtoul((*t)->lexeme, NULL, 10);
    if (errno || count > stmt->string->length + 1) {
        fprintf(stderr, "Write count exceeds string storage\n");
        return 0;
    }
    stmt->count = count;
    *t = (*t)->next;
    return take(t, RPAREN) && take(t, SEMI);
}

static ast_t *parse_main(const token_t **t)
{
    *t = (*t)->next;
    if (!word(*t, "main")) {
        fprintf(stderr, "Expected main\n");
        return NULL;
    }
    ast_t *root = node(*t, NULL, NULL);
    if (!root)
        return NULL;
    *t = (*t)->next;
    if (!take(t, LPAREN))
        goto invalid;
    if (word(*t, "void"))
        *t = (*t)->next;
    if (!take(t, RPAREN) || !take(t, LBRACE))
        goto invalid;

    write_stmt_t **tail = &root->writes;
    while (word(*t, "write")) {
        *tail = calloc(1, sizeof **tail);
        if (!*tail) {
            perror("calloc");
            ast_free(root);
            return NULL;
        }
        if (!parse_write(t, *tail))
            goto invalid;
        tail = &(*tail)->next;
    }
    if (word(*t, "return")) {
        *t = (*t)->next;
        root->left = expression(t);
        if (!root->left || !take(t, SEMI))
            goto invalid;
    }
    if (take(t, RBRACE))
        return root;
invalid:
    fprintf(stderr, "Invalid main function near %s\n", *t ? (*t)->lexeme : "end of input");
    ast_free(root);
    return NULL;
}

ast_t *parser_parse(const token_t *tokens)
{
    ast_t *tree = word(tokens, "int") ? parse_main(&tokens) : expression(&tokens);
    if (tree && tokens) {
        fprintf(stderr, "Unexpected token '%s'\n", tokens->lexeme);
        ast_free(tree);
        return NULL;
    }
    return tree;
}
