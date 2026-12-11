#include "codegen.h"
#include <stdio.h>
#include <stdlib.h>

static void print_tree(const ast_t *tree)
{
    if (tree->token->ty == NUMBER) {
        printf("%s", tree->token->lexeme);
        return;
    }
    printf("(%s ", tree->token->lexeme);
    print_tree(tree->left);
    putchar(' ');
    print_tree(tree->right);
    putchar(')');
}

static int compile_tree(const ast_t *tree)
{
    FILE *out = fopen("out.s", "w");
    if (!out) {
        perror("out.s");
        return EXIT_FAILURE;
    }
    int result = codegen(out, tree);
    if (fclose(out)) {
        perror("out.s");
        return EXIT_FAILURE;
    }
    if (result)
        return EXIT_FAILURE;

    if (system("as --64 -o out.o out.s") != 0) {
        fprintf(stderr, "Assembly failed\n");
        return EXIT_FAILURE;
    }
    if (system("ld -m elf_x86_64 -o a.out out.o") != 0) {
        fprintf(stderr, "Linking failed\n");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

int main(int argc, char **argv)
{
    if (argc > 2) {
        fprintf(stderr, "Usage: %s 'expression or main function'\n", argv[0]);
        return EXIT_FAILURE;
    }
    token_t *tokens = lexer_parse(argc == 2 ? argv[1] : "1 + 2");
    if (!tokens)
        return EXIT_FAILURE;
    ast_t *tree = parser_parse(tokens);
    if (!tree) {
        lexer_free(tokens);
        return EXIT_FAILURE;
    }
    if (tree->token->ty != WORD) {
        print_tree(tree);
        putchar('\n');
    }
    int status = compile_tree(tree);
    ast_free(tree);
    lexer_free(tokens);
    return status;
}
