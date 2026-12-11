#ifndef CODEGEN_H
#define CODEGEN_H

#include "parser.h"
#include <stdio.h>

int codegen(FILE *out, const ast_t *tree);

#endif
