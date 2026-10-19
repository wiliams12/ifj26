/* Symbol table implementation */
/* Author: Samuel Dinga		   */

#include "symtable.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

node_t* bst_create_node(char *key, void *data) {
	node_t *tree = malloc(sizeof(node_t) + strlen(key));
	if (tree == NULL) {
		fprintf(stderr, "BST: Memory allocation error\n");
		exit(1);
	}
	strcpy(tree->id, key);
	tree->data = data;
	tree->left_tree = NULL;
	tree->right_tree = NULL;
	tree->height = 0;
	return tree;
}

