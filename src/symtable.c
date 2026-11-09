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
		error_exit("Allocation error", ERR_INTERNAL, __LINE__);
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
		error_exit("Allocation error", ERR_INTERNAL, __LINE__);
	}
	new->name = strdup(name);
	if(new->name == NULL) {
		error_exit("Strdup error", ERR_INTERNAL, __LINE__);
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
		error_exit("Allocation error", ERR_INTERNAL, __LINE__);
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

void destroy_param_group(param_group_t* g) {
	if(g == NULL) return;
	delete_params(g->params);
	destroy_param_group(g->next);
	free(g);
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
		destroy_param_group(data->param_groups);
		if(data->label != NULL) {
			free(data->label);
		}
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
	if(stack == NULL) return;
	stack->top = NULL;
}

void scope_stack_push(scope_stack_t *stack, symtab_t tab) {
	if(stack == NULL) return;
	scope_stack_item_t *new = malloc(sizeof(scope_stack_item_t));
	if(new == NULL) {
		error_exit("Allocation error", ERR_INTERNAL, __LINE__);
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

symtab_t init_builtin_func(symtab_t global_tab) {
	// print(value: Any): Unit
    data_func_t *f_print = create_function(TYPE_UNIT);
    param_group_t *g_print = add_param_group(f_print);
    add_param_to_group(g_print, "value", TYPE_ANY);
    f_print->is_builtin = true;
    f_print->is_defined = true;
    global_tab = insert_func(global_tab, "print", f_print);

    // readLine(): String
    data_func_t *f_readLine = create_function(TYPE_STRING);
    add_param_group(f_readLine); // 1 prázdny zoznam parametrov ()
    f_readLine->is_builtin = true;
    f_readLine->is_defined = true;
    global_tab = insert_func(global_tab, "readLine", f_readLine);

    // readInt(): Int
    data_func_t *f_readInt = create_function(TYPE_INT);
    add_param_group(f_readInt);
    f_readInt->is_builtin = true;
    f_readInt->is_defined = true;
    global_tab = insert_func(global_tab, "readInt", f_readInt);

    // readDouble(): Double
    data_func_t *f_readDouble = create_function(TYPE_DOUBLE);
    add_param_group(f_readDouble);
    f_readDouble->is_builtin = true;
    f_readDouble->is_defined = true;
    global_tab = insert_func(global_tab, "readDouble", f_readDouble);

    // readBoolean(): Boolean (Rozšírenie BOOLTHEN)
    data_func_t *f_readBoolean = create_function(TYPE_BOOL);
    add_param_group(f_readBoolean);
    f_readBoolean->is_builtin = true;
    f_readBoolean->is_defined = true;
    global_tab = insert_func(global_tab, "readBoolean", f_readBoolean);

    // toStr(value: Any): String
    data_func_t *f_toStr = create_function(TYPE_STRING);
    param_group_t *g_toStr = add_param_group(f_toStr);
    add_param_to_group(g_toStr, "value", TYPE_ANY);
    f_toStr->is_builtin = true;
    f_toStr->is_defined = true;
    global_tab = insert_func(global_tab, "toStr", f_toStr);

    // toInt(value: Double): Int
    data_func_t *f_toInt = create_function(TYPE_INT);
    param_group_t *g_toInt = add_param_group(f_toInt);
    add_param_to_group(g_toInt, "value", TYPE_DOUBLE);
    f_toInt->is_builtin = true;
    f_toInt->is_defined = true;
    global_tab = insert_func(global_tab, "toInt", f_toInt);

    // strLength(value: String): Int
    data_func_t *f_strLength = create_function(TYPE_INT);
    param_group_t *g_strLength = add_param_group(f_strLength);
    add_param_to_group(g_strLength, "value", TYPE_STRING);
    f_strLength->is_builtin = true;
    f_strLength->is_defined = true;
    global_tab = insert_func(global_tab, "strLength", f_strLength);

    // subStr(value: String, start: Int, end: Int): String
    data_func_t *f_subStr = create_function(TYPE_STRING);
    param_group_t *g_subStr = add_param_group(f_subStr);
    add_param_to_group(g_subStr, "value", TYPE_STRING);
    add_param_to_group(g_subStr, "start", TYPE_INT);
    add_param_to_group(g_subStr, "end", TYPE_INT);
    f_subStr->is_builtin = true;
    f_subStr->is_defined = true;
    global_tab = insert_func(global_tab, "subStr", f_subStr);

    // ord(value: String, index: Int): Int
    data_func_t *f_ord = create_function(TYPE_INT);
    param_group_t *g_ord = add_param_group(f_ord);
    add_param_to_group(g_ord, "value", TYPE_STRING);
    add_param_to_group(g_ord, "index", TYPE_INT);
    f_ord->is_builtin = true;
    f_ord->is_defined = true;
    global_tab = insert_func(global_tab, "ord", f_ord);

    // chr(code: Int): String
    data_func_t *f_chr = create_function(TYPE_STRING);
    param_group_t *g_chr = add_param_group(f_chr);
    add_param_to_group(g_chr, "code", TYPE_INT);
    f_chr->is_builtin = true;
    f_chr->is_defined = true;
    global_tab = insert_func(global_tab, "chr", f_chr);

    return global_tab;
}




