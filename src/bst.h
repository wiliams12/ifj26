#ifndef _BST_H
#define _BST_H

typedef enum {
	VARIABLE,
	FUNCTION
} data_type;


typedef struct node {
	char *key;
	data_type type;
	void *data;
	int height;
	struct node *left;
	struct node *right;
} node_t;

node_t* bst_insert(node_t *tree, char *key, data_type t, void *data);
node_t* bst_search(node_t *tree, char *key);
void bst_destroy(node_t *tree);



#endif
