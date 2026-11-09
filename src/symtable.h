/* Symbol table header file */
/* Author: Samuel Dinga		*/




#ifndef _SYMTABLE_H
#define _SYMTABLE_H
#include "bst.h"
#include <stdbool.h>

typedef enum {
	TYPE_INT,
	TYPE_DOUBLE,
	TYPE_STRING,
	TYPE_BOOL,
	TYPE_UNIT
} var_type;

typedef struct param {
	char *name;
	var_type type;
	struct param *next;
} param_t;

typedef node_t* symtab_t;

typedef struct data_function {
	param_t *params;
	int param_num;
	var_type return_type;
	bool is_defined;
	bool is_main;
	//TODO find out if other bools are necessary [is_main, is_built_in...]
} data_func_t;

typedef struct {
	var_type type;
	int scope;
	bool is_modifiable;
	bool is_init;
	//TODO find out if other bools are necessary
} data_var_t;

typedef struct scope_stack_item {
	symtab_t table;
	struct scope_stack_item *next;
} scope_stack_item_t;


typedef struct scope_stack {
	scope_stack_item_t *top;
} scope_stack_t;


data_func_t* create_function(var_type return_type);
void add_param(data_func_t* f, char *name, var_type type);
data_var_t* create_variable(var_type type, int scope, bool is_modifiable, bool is_init);
symtab_t insert_func(symtab_t symtab, char *name, data_func_t *data);
symtab_t insert_var(symtab_t symtab, char *name, data_var_t *data);
//TODO contemplate the return value of a search function
void destroy_symt(symtab_t t);
node_t* symtab_search(symtab_t symtab, char *key);
void scope_stack_init(scope_stack_t *stack);
void scope_stack_push(scope_stack_t *stack, symtab_t tab);
void scope_stack_pop(scope_stack_t *stack);
symtab_t scope_stack_top(scope_stack_t *stack);
bool scope_stack_is_empty(scope_stack_t *stack);
void scope_stack_destroy(scope_stack_t *stack);
node_t* scope_stack_search(scope_stack_t *stack, char *key);

#endif
