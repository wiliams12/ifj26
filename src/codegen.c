/* Project: Compiler implementation for IFJ26 imperative language
 * File: codegen.c
 * Authors: Samuel Dinga (xdingas00)
 */


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "error.h"
#include "codegen.h"


typedef 




/* Counter for generating unique labels (L_if_1, L_while_cond_2, ...) */
static int label_counter = 0;


/**
 * @brief Helper function to create labels.
 * @param prefix Holds the prefix type (if, else, ...)
 * @param output Tells us where to store the label.
 * @param out_size Size of the label including \0.
 */
void create_unique_label(const char *prefix, char *output, size_t out_size) {
	snprintf(output, out_size, "$%s_%d", prefix, label_counter++);
}





//TODO find out a way to go through all the variables and declare them





