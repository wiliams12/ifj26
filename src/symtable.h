/* Symbol table header file */
/* Author: Samuel Dinga		*/




#ifndef _SYMTABLE_H
#define _SYMTABLE_H

enum return_type { integer };

typedef struct node {
	struct node *left_tree;
	struct node *right_tree;
	void *data;
	int height;
	char id[];
} node_t;


typedef struct data_function {
	int num_of_param;
	enum return_type;

	char param[];
} data_function_t;



#endif
