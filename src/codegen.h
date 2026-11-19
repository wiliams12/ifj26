/* Project: Compiler implementation for IFJ26 imperative language
 * File: codegen.h
 * Authors: Samuel Dinga (xdingas00)
 */


#ifndef _CODEGEN_H
#define _CODEGEN_H

#include "ast.h"
#include "symtable.h"



void generate_code(ASTNode *root, symtab_t global_symtable);


#endif
