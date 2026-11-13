/* Project: Compiler implementation for IFJ26 imperative language
 * File: codegen.c
 * Authors: Samuel Dinga (xdingas00)
 */


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "error.h"
#include "codegen.h"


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


/**
 * @brief Helper functions to print instructions to stdout.
 * @param inst Pointer to instruction string.
 * @param arg* Pointer to arguments of the instructon
 */
void print_inst(const char *inst) {
	printf("%s\n", inst);
}


void print_inst_arg1(const char *inst, const char *arg1) {
	printf("%s %s\n", inst, arg1);
}


void print_inst_arg2(const char *inst, const char *arg1, const char *arg2) {
	printf("%s %s %s\n", inst, arg1, arg2);
}


void print_inst_arg3(const char *inst, const char *arg1, const char *arg2, const char *arg3) {
	printf("%s %s %s %s\n", inst, arg1, arg2, arg3);
}


/**
 * @brief Helper function to print labels
 * @param label Pointer to string containing label
 */
void print_label(const char *label) {
	printf("LABEL %s\n", label);
}







