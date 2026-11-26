/* Project: Compiler implementation for IFJ26 imperative language
 * File: var_type.h
 * Authors: Samuel Dinga (xdingas00)
 */

#ifndef _VAR_TYPE
#define _VAR_TYPE

/**
 * @brief Enumeration of supported variables and return data types.
 */
typedef enum {
    TYPE_INT,    /* Integer value type Int */
    TYPE_DOUBLE, /* Decimal type Double */
    TYPE_STRING, /* String type String */
    TYPE_BOOL,   /*Boolean type Boolean */
    TYPE_UNIT,   /* Type Unit () */
    TYPE_ANY,    /* Supplementary type Any for func parameters */
    TYPE_UNKNOWN /* Supplementary type for yet undetermined var_type */
} var_type;

#endif
