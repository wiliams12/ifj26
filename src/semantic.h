#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"
#include "error.h"
#include "symtable.h"

ErrorCode semantic_check(ASTNode *program);

#endif