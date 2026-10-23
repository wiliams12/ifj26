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

void bst_init(node_t **tree);
void bst_insert(node_t *tree, char *key, void *data);
void bst_search(node_t *tree, char *key);




#endif
