/* Declarations of BST functions and defining a node
 * Author: Samuel Dinga (xdingas00)
 */


#ifndef _BST_H
#define _BST_H

typedef enum {
	VARIABLE,
	FUNCTION
} symbol_type;


typedef struct node {
	char *key;
	symbol_type type;
	void *data;
	int height;
	struct node *left;
	struct node *right;
} node_t;

int get_height(node_t *n);
int get_balance(node_t *n);
node_t* bst_insert(node_t *tree, char *key, symbol_type t, void *data);
node_t* bst_search(node_t *tree, char *key);
void bst_destroy(node_t *tree);



#endif
