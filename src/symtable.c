/* Symbol table implementation */
/* Author: Samuel Dinga		   */

#include "symtable.h"
#include "bst.h"
#include "error.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>



data_func_t* create_function(var_type return_type) {
	data_func_t *new = malloc(sizeof(data_func_t));
	if(new == NULL) {
		error_exit("Allocation error", ERR_INTERNAL, 16);
	}
	new->return_type = return_type;
	new->param_groups_num = 0;
	new->param_groups = NULL;
	new->is_defined = false;
	new->is_main = false;
	new->is_builtin = false;
	new->label = NULL;
	return new;
}

param_t* create_param(char *name, var_type type) {
	param_t *new = malloc(sizeof(param_t));
	if(new == NULL) {
		error_exit("Allocation error", ERR_INTERNAL, 28);
	}
	new->name = strdup(name);
	if(new->name == NULL) {
		error_exit("Strdup error", ERR_INTERNAL, 32);
	}
	new->type = type;
	new->next = NULL;
	return new;
}

void add_param_to_group(param_group_t *g, char *name, var_type type) {
	if(g == NULL) return;
	if(g->params == NULL) {
		g->params = create_param(name, type);
		g->param_num++;
		return;
	}
	param_t *tmp = g->params;
	while(tmp->next != NULL) {
		tmp = tmp->next;
	}
	tmp->next = create_param(name, type);
	g->param_num++;
}

param_group_t* add_param_group(data_func_t *f) {
	if(f == NULL) return NULL;
	param_group_t *new = malloc(sizeof(param_group_t));
	if(new == NULL) {
		error_exit("Allocation error", ERR_INTERNAL, __LINE__);
	}

	new->next = NULL;
	new->param_num = 0;
	new->params = NULL;
	
	if(f->param_groups == NULL) {
		f->param_groups = new;
	}
	else {
		param_group_t *tmp = f->param_groups;
		while(tmp->next != NULL) {
			tmp = tmp->next;
		}
		tmp->next = new;
	}
	f->param_groups_num++;
	return new; 
}

data_var_t* create_variable(var_type type, int scope, bool is_modifiable, bool is_init) {
	data_var_t* new = malloc(sizeof(data_var_t));
	if(new == NULL) {
		error_exit("Allocation error", ERR_INTERNAL, 57);
	}
	new->type = type;
	new->scope = scope;
	new->is_modifiable = is_modifiable;
	new->is_init = is_init;
	return new;
}


symtab_t insert_func(symtab_t symtab, char *name, data_func_t *data) {
	symtab_t tab = bst_insert(symtab, name, FUNCTION, (void*)data);
	return tab;
}

symtab_t insert_var(symtab_t symtab, char *name, data_var_t *data) {
	symtab_t tab = bst_insert(symtab, name, VARIABLE, (void*)data);
	return tab;
}


node_t* symtab_search(symtab_t symtab, char *key) {
	return bst_search(symtab, key);
}

void delete_params(param_t *p) {
	if(p == NULL) {
		return;
	}
	if(p->name != NULL) {
		free(p->name);
	}
	delete_params(p->next);
	free(p);
}

void destroy_internals(node_t *node) {
	if(node == NULL) {
		return;
	}
	if(node->data == NULL) {
		return;
	}
	if(node->type == FUNCTION) {
		data_func_t *data = (data_func_t *)(node->data);
		delete_params(data->params);
		free(data);
	}
	if(node->type == VARIABLE) {
		free(node->data);
	}
}

void destroy_symt(symtab_t t) {
	bst_destroy(t);
}

void scope_stack_init(scope_stack_t *stack) {
	stack->top = NULL;
}

void scope_stack_push(scope_stack_t *stack, symtab_t tab) {
	scope_stack_item_t *new = malloc(sizeof(scope_stack_item_t));
	if(new == NULL) {
		error_exit("Allocation error", ERR_INTERNAL, 120);
	}
	new->next = stack->top;
	new->table = tab;
	stack->top = new;
}

bool scope_stack_is_empty(scope_stack_t *stack) {
	if(stack == NULL) return true;
	if(stack->top == NULL) return true;
	return false;
}

void scope_stack_pop(scope_stack_t *stack) {
	if(!scope_stack_is_empty(stack)) {
		scope_stack_item_t *temp = stack->top;
		stack->top = stack->top->next;
		destroy_symt(temp->table);
		free(temp);
	}
}

symtab_t scope_stack_top(scope_stack_t *stack) {
	if(!scope_stack_is_empty(stack)) {
		return stack->top->table;
	}
	return NULL;
}

void scope_stack_destroy(scope_stack_t *stack) {
	while(!scope_stack_is_empty(stack)) {
		scope_stack_pop(stack);
	}
}

node_t* scope_stack_search(scope_stack_t *stack, char *key) {
	if(scope_stack_is_empty(stack) || key == NULL) {
		return NULL;
	}
	scope_stack_item_t *item = stack->top;
	node_t *node = NULL;
	while(item != NULL) {
		node = symtab_search(item->table, key);
		if(node != NULL) {
			break;
		}
		item = item->next;
	}
	return node;
}


