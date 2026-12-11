#include "codegen.h"
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

/* Each subtree leaves its result in %rax and restores the stack pointer. */
static int emit_expr(FILE *out, const ast_t *tree)
{
    if (tree->token->ty == NUMBER) {
        errno = 0;
        long long value = strtoll(tree->token->lexeme, NULL, 10);
        if (errno == ERANGE || value > INT64_MAX) {
            fprintf(stderr, "Integer literal out of range: %s\n", tree->token->lexeme);
            return -1;
        }
        fprintf(out, "\tmovabsq $%lld, %%rax\n", value);
        return 0;
    }

    if (emit_expr(out, tree->left))
        return -1;
    fputs("\tpushq %rax\n", out);
    if (emit_expr(out, tree->right))
        return -1;
    fputs("\tmovq %rax, %rcx\n\tpopq %rax\n", out);

    switch (tree->token->ty) {
    case PLUS:  fputs("\taddq %rcx, %rax\n", out); break;
    case MINUS: fputs("\tsubq %rcx, %rax\n", out); break;
    case STAR:  fputs("\timulq %rcx, %rax\n", out); break;
    case SLASH: fputs("\tcqto\n\tidivq %rcx\n", out); break;
    default:
        fprintf(stderr, "Unsupported operator: %s\n", tree->token->lexeme);
        return -1;
    }
    return 0;
}

static void emit_write(FILE *out, const write_stmt_t *stmt, size_t id)
{
    fprintf(out, ".section .rodata\n.Lstr%zu:\n", id);
    for (size_t i = 0; i < stmt->string->length; i++)
        fprintf(out, "\t.byte %u\n", (unsigned)(unsigned char)stmt->string->lexeme[i]);
    fputs("\t.byte 0\n.text\n", out);
    fprintf(out, "\tmovl $1, %%eax\n\tmovl $%d, %%edi\n"
                 "\tleaq .Lstr%zu(%%rip), %%rsi\n\tmovq $%zu, %%rdx\n\tsyscall\n",
            stmt->fd, id, stmt->count);
}

int codegen(FILE *out, const ast_t *tree)
{
    fputs(".text\n.globl _start\n_start:\n", out);
    if (tree->token->ty == WORD) {
        size_t id = 0;
        for (const write_stmt_t *w = tree->writes; w; w = w->next)
            emit_write(out, w, id++);
        tree = tree->left;
    }
    if (!tree)
        fputs("\txorl %eax, %eax\n", out);
    else if (emit_expr(out, tree))
        return -1;
    /* Linux x86-64 exit(result). */
    fputs("\tmovq %rax, %rdi\n\tmovl $60, %eax\n\tsyscall\n"
          ".section .note.GNU-stack,\"\",@progbits\n", out);
    if (ferror(out)) {
        fprintf(stderr, "Failed to write assembly\n");
        return -1;
    }
    return 0;
}
