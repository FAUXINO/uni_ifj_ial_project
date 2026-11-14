#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"
#include "symtable.h"

void semantic_analyze(ASTNode* program, SymTable* st);

#endif