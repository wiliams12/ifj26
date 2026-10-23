#include <stdlib.h>
#include <string.h>
#include "bst.h"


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


node_t* create_node(char *key, data_type type, void *data) {
	node_t *node = malloc(sizeof(node_t));
	if(node==NULL) {
		//malloc fail
		exit(1);
	}
	node->key = strdup(key);
	node->data = data;
	node->type = type;
	node->left = NULL;
	node->right = NULL;
	node->height = 1;
	return node;
}

node_t* bst_insert(node_t *tree, char *key, data_type t, void *data) {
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
		tree->data = data;
		tree->type = t;
	}
	
	tree->height = max(get_height(tree->left), get_height(tree->right))+1;
	if(get_balance(tree)>1) {
		if(get_balance(tree->left)< -1) {
			//TODO
		}
		//TODO
	}


	return tree;
}
