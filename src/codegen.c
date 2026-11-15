/* Project: Compiler implementation for IFJ26 imperative language
 * File: codegen.c
 * Authors: Samuel Dinga (xdingas00)
 */


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "error.h"
#include "symtable.h"
#include "codegen.h"


#define MAX_LOCAL_VARS 1024

typedef struct {
	const char *name;
	int unique;
	int depth;
	var_type type;
	//TODO finish
} var_info;


static var_info vars[MAX_LOCAL_VARS];
static int var_counter = 0;
static int var_id_counter = 0;
static int depth;

// TODO finish (other counters maybe bools)


/* Counter for generating unique labels (L_if_1, L_while_cond_2, ...) */
static int label_counter = 0;


/**
 * @brief Helper function to create labels.
 * @param prefix Holds the prefix type (if, else, ...)
 * @param output Tells us where to store the label.
 * @param out_size Size of the label including \0.
 */
void create_unique_label(const char *prefix, char *output, size_t out_size) {
	snprintf(output, out_size, "$%s_%d", prefix, label_counter++);
}


static void add_var(const char *name, int unique, var_type type) {
	if(name == NULL) return;  /* Look for better alternatives */
	vars[var_counter].name = name;
	vars[var_counter].unique = type;
	vars[var_counter].type = type;
	vars[var_counter].depth = depth;
	var_counter++;
}



static void clear_vars() {
	var_counter = 0;
}



static var_info* get_var(const char *name) {
	if(name == NULL) return NULL; /* Look for better alternatives */
	var_info* ret = NULL;
	for(int i = var_counter - 1; i >= 0; i--) {
		if(strcmp(vars[i].name, name) == 0) {
			ret = &(vars[i]);
			break;
		}
	}
	return ret;
}






//TODO find out a way to go through all the variables and declare them


void generate_code(ASTNode *root, symtab_t global_symtable) {
	if(root == NULL || root->type != AST_PROGRAM) return; /* Am I sure? */

	print_header();

	for(int i = 0; i < root->children_count; i++) {
		ASTNode *child = root->children[i];
		if (child->type == AST_FUNCTION) {
			gen_function(child);
		}
	}

}


