/* Symbol table header file */
/* Author: Samuel Dinga		*/




#ifndef _SYMTABLE_H
#define _SYMTABLE_H

enum return_type { integer };


/*Node of the BST */
typedef struct node {
	struct node *left_tree;
	struct node *right_tree;
	void *data;
	int height;
	char id[];
} node_t;

/*Data structure for function indetifier*/
typedef struct data_function {
	int num_of_param;
	enum return_type;

	char param[];
} data_function_t;

/*Data structure for variable identifier*/
typedef struct data_var {
	bool modifiable;
	//TODO
	
	
} data_var_t;





//TODO other functions

#endif
