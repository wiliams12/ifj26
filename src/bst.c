#include <stdlib.h>
#include <string.h>
#include "bst.h"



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
	node->height = 0;
	return node;
}
