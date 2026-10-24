/* Symbol table header file */
/* Author: Samuel Dinga		*/




#ifndef _SYMTABLE_H
#define _SYMTABLE_H
#include "bst.h"

typedef enum {
	TYPE_INT,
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
	//TODO find out if other bools are necessary [is_main, is_built_in...]
} data_func_t;

typedef struct {
	var_type type;
	int scope;
	bool is_modifiable;
	bool is_init;
	//TODO find out if other bools are necessary
} data_var_t;

data_func_t* create_function(var_type return_type) {
	data_func_t *new = malloc(sizeof(data_func_t));
	if(new == NULL) {
		exit(1); //ALLOCATION ERROR
	}
	new->return_type = return_type;
	new->param_num = 0;
	new->params = NULL;
	new->is_init = false;
	return new;
}

param_t* add_param(data_func_t* f, char *name, var_type type) {
	if(f->params == NULL) {
		f->params = malloc(sizeof(param_t));
		if(f->params == NULL) {
			exit(1); //ALLOCATION ERROR
		}
	}
	else {

	}

//TODO finish

}


#endif
