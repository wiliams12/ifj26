/* Definitions of BST functions
 * Author: Samuel Dinga (xdingas00)
 */



#include <stdlib.h>
#include <string.h>
#include "bst.h"
#include "error.h"


int max(int a, int b) {
	return a < b ? b : a;
}

int get_height(node_t *n) {
	if(n==NULL) {
		return 0;
	}
	return n->height;
}

int get_balance(node_t *n) {
	if (n==NULL) {
		return 0;
	}
	return (get_height(n->left) - get_height(n->right));
}

node_t* rotate_left(node_t *x) {
	node_t *y = x->right;
	node_t *st = y->left;

	y->left = x;
	x->right = st;

	x->height = max(get_height(x->left), get_height(x->right)) + 1;
	y->height = max(get_height(y->left), get_height(y->right)) + 1;
	return y;
}

node_t* rotate_right(node_t *x) {
	node_t *y = x->left;
	node_t *st = y->right;

	y->right = x;
	x->left = st;

	x->height = max(get_height(x->left), get_height(x->right)) + 1;
	y->height = max(get_height(y->left), get_height(y->right)) + 1;
	return y;
}

node_t* create_node(char *key, symbol_type type, void *data) {
	node_t *node = malloc(sizeof(node_t));
	if(node==NULL) {
		error_exit("Allocation error", ERR_INTERNAL, __LINE__);
	}
	node->key = strdup(key);
	if(node->key == NULL) {
		error_exit("Strdup error", ERR_INTERNAL, __LINE__);
	}
	node->data = data;
	node->type = type;
	node->left = NULL;
	node->right = NULL;
	node->height = 1;
	return node;
}


/* Declaration of a function used to destroy the data pointer in node
 * Because of the variability of the data, this function will be further
 * defined in the symtable implementation */

void destroy_internals(node_t *node);




node_t* bst_insert(node_t *tree, char *key, symbol_type t, void *data) {
	if(tree==NULL) {
		return create_node(key, t, data);
	}
	
	if(strcmp(key, tree->key) < 0) {
		tree->left = bst_insert(tree->left, key, t, data);
	}
	else if(strcmp(key, tree->key) > 0) {
		tree->right = bst_insert(tree->right, key, t, data);
	}
	else {
		destroy_internals(tree);
		tree->data = data;
		tree->type = t;
	}
	
	tree->height = max(get_height(tree->left), get_height(tree->right))+1;

	if(get_balance(tree)>1) {
		if(strcmp(key, tree->left->key) > 0) {
			tree->left = rotate_left(tree->left);
		}
		return rotate_right(tree);
	}

	if(get_balance(tree)< -1) {
		if(strcmp(key, tree->right->key)<0) {
			tree->right = rotate_right(tree->right);
		}
		return rotate_left(tree);
	}


	return tree;
}


node_t* bst_search(node_t *tree, char *key) {
	if(tree == NULL) {
		return NULL;
	}
	if(strcmp(key, tree->key) < 0) {
		return bst_search(tree->left, key);
	}
	if(strcmp(key, tree->key) > 0) {
		return bst_search(tree->right, key);
	}
	return tree;
}


void bst_destroy(node_t *tree) {
	if(tree == NULL) {
		return;
	}
	bst_destroy(tree->left);
	bst_destroy(tree->right);
	free(tree->key);
	destroy_internals(tree);
	free(tree);
}
