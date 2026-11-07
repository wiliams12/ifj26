/*
* AI CODE
*   prompt " Here is my parser.c file. Write tests for everything including AST tree creation, input files etc. Create a test comparable to one a teacher might use for evaluating students."
*
*
 * IFJ26 project
 * Author: Marco Šuga - xsugama00 , Chat GPT
 *
 * Tests for parser.c and expression_parser.c.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"
#include "scanner.h"
#include "ast.h"
#include "error.h"

/* One test case: source code and expected parser result. */
typedef struct {
    const char *name;
    const char *source;
    ErrorCode expected_result;
    bool check_precedence;
} ParserTest;





/*
 * Checks the AST structure of the expression:
 *
 *     1 + 2 * 3
 *
 * Expected structure:
 *
 *          +
 *         / \
 *        1   *
 *           / \
 *          2   3
 *
 * The root of the expression should therefore be '+'.
 */
static bool check_precedence_tree(const ASTNode *root)
{
    const ASTNode *function;
    const ASTNode *block;
    const ASTNode *declaration;
    const ASTNode *expression;

    if (root == NULL || root->type != AST_PROGRAM)
        return false;

    if (root->children_count != 1)
        return false;

    function = root->children[0];

    if (function->type != AST_FUNCTION || function->children_count != 3)
        return false;

    block = function->children[2];

    if (block->type != AST_BLOCK || block->children_count < 1)
        return false;

    declaration = block->children[0];

    if (declaration->type != AST_VAR_DECL ||
        declaration->children_count != 2) {
        return false;
    }

    expression = declaration->children[1];

    if (expression->type != AST_BINARY_OP ||
        expression->value == NULL ||
        strcmp(expression->value, "+") != 0) {
        return false;
    }

    if (expression->children_count != 2)
        return false;

    if (expression->children[1]->type != AST_BINARY_OP ||
        expression->children[1]->value == NULL ||
        strcmp(expression->children[1]->value, "*") != 0) {
        return false;
    }

    return true;
}


/*
 * Runs one parser test.
 *
 * Creates a temporary input file, initializes the scanner and parser,
 * calls parse_program(), and compares the result with the expected code.
 */
static bool run_parser_test(const ParserTest *test)
{
    FILE *input;
    Parser parser;
    ASTNode *root = NULL;
    ErrorCode result;
    bool passed = true;

    input = tmpfile();

    if (input == NULL) {
        fprintf(stderr, "ERROR: Could not create temporary file.\n");
        return false;
    }

    if (fputs(test->source, input) == EOF) {
        fprintf(stderr, "ERROR: Could not write to temporary file.\n");
        fclose(input);
        return false;
    }

    rewind(input);

    /* Initialize scanner and parser for this test. */
    scanner_init();
    parser_init(&parser, input);

    result = parse_program(&parser, &root);

    /* Check the returned error code. */
    if (result != test->expected_result) {
        printf("[FAIL] %s\n", test->name);
        printf("       Expected: %d, got: %d\n",
               test->expected_result, result);
        passed = false;
    }

    /* Successful parsing must produce an AST root. */
    if (result == ERR_NONE && root == NULL) {
        printf("[FAIL] %s\n", test->name);
        printf("       Parser returned success but AST root is NULL.\n");
        passed = false;
    }

    /* Failed parsing must not leave an AST root behind. */
    if (result != ERR_NONE && root != NULL) {
        printf("[FAIL] %s\n", test->name);
        printf("       Parser returned an error but AST root is not NULL.\n");
        passed = false;
    }

    /* Check the expression precedence tree when requested. */
    if (result == ERR_NONE && test->check_precedence) {
        if (!check_precedence_tree(root)) {
            printf("[FAIL] %s\n", test->name);
            printf("       Incorrect AST structure for operator precedence.\n");
            passed = false;
        }
    }

    if (passed)
        printf("[PASS] %s\n", test->name);

    /* Free all allocated resources. */
    ast_free(root);
    parser_free(&parser);
    scanner_free();
    fclose(input);

    return passed;
}


/*
 * Main test runner.
 */
int main(void)
{
    const ParserTest tests[] = {
        {
            "Minimal valid program",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Valid expression and operator precedence",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = 1 + 2 * 3\n"
            "    return\n",
            ERR_NONE,
            true
        },

        {
            "Single-line function body",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Int = 42\n",
            ERR_NONE,
            false
        },

        {
            "Missing main function",
            "import ifj26.*\n"
            "def helper(): Unit = 1\n",
            ERR_UNDEFINED,
            false
        },

        {
            "Duplicate main function",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit = 1\n"
            "@main\n"
            "def anotherMain(): Unit = 2\n",
            ERR_REDEFINED,
            false
        },

        {
            "Missing import statement",
            "@main\n"
            "def main(): Unit = 1\n",
            ERR_SYNTAX,
            false
        },

        {
            "Invalid expression",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = 1 +\n"
            "    return\n",
            ERR_SYNTAX,
            false
       
        },

        {
            "Function with two parameters",
            "import ifj26.*\n"
            "def add(a: Int, b: Int): Int = a + b\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function without parentheses",
            "import ifj26.*\n"
            "def answer: Int = 42\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function with empty parameter list",
            "import ifj26.*\n"
            "def answer(): Int = 42\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Variable declarations with explicit and inferred types",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = 10\n"
            "    var y = 20\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Variable assignment",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    var counter: Int = 0\n"
            "    counter = counter + 1\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Variable declaration without initializer",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },
                {
            "Function call with arguments",
            "import ifj26.*\n"
            "def add(a: Int, b: Int): Int = a + b\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val result = add(10, 20)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Standalone function call",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    print(42)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function call with identifier arguments",
            "import ifj26.*\n"
            "def add(a: Int, b: Int): Int = a + b\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = 10\n"
            "    val y: Int = 20\n"
            "    val result = add(x, y)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Return with expression",
            "import ifj26.*\n"
            "def getAnswer(): Int =\n"
            "    return 42\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "If-else statement",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = 3\n"
            "    if x < 5 then\n"
            "        print(1)\n"
            "    else\n"
            "        print(2)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "While loop",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    var x: Int = 3\n"
            "    while x > 0 do\n"
            "        x = x - 1\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Nested if inside while",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    var x: Int = 3\n"
            "    while x > 0 do\n"
            "        if x > 1 then\n"
            "            print(x)\n"
            "        else\n"
            "            print(0)\n"
            "        x = x - 1\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "If statement without else",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = 3\n"
            "    if x < 5 then\n"
            "        print(x)\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },
                {
            "Multiple nested if statements",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = 10\n"
            "    if x > 5 then\n"
            "        if x > 8 then\n"
            "            print(\"A\")\n"
            "        else\n"
            "            print(\"B\")\n"
            "    else\n"
            "        print(\"C\")\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Nested while loops",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    var x: Int = 0\n"
            "    while x < 10 do\n"
            "        var y: Int = 0\n"
            "        while y < 5 do\n"
            "            y = y + 1\n"
            "        x = x + 1\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "If containing while loop",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    var x: Int = 0\n"
            "    if x == 0 then\n"
            "        while x < 5 do\n"
            "            x = x + 1\n"
            "    else\n"
            "        print(x)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Statements after while loop",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    var x: Int = 0\n"
            "    while x < 5 do\n"
            "        x = x + 1\n"
            "    print(x)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "While containing if-else",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    var x: Int = 0\n"
            "    while x < 10 do\n"
            "        if x < 5 then\n"
            "            x = x + 1\n"
            "        else\n"
            "            x = x + 2\n"
            "    return\n",
            ERR_NONE,
            false
        },

            {
        "Multiple statements in nested blocks",
        "import ifj26.*\n"
        "@main\n"
        "def main(): Unit =\n"
        "    val x: Int = 0\n"
        "    if x == 0 then\n"
        "        val a: Int = 10\n"
        "        val b: Int = 20\n"
        "        val sum: Int = a + b\n"
        "        print(sum)\n"
        "    else\n"
        "        val c: Int = 30\n"
        "        print(c)\n"
        "    return\n",
        ERR_NONE,
        false
        },

        {
            "Empty if body",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if 5 > 3 then\n"
            "    else\n"
            "        print(\"B\")\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Empty while body",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    while 5 > 3 do\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Missing then keyword",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if 5 > 3\n"
            "        print(\"A\")\n"
            "    else\n"
            "        print(\"B\")\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Missing do keyword",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    while 5 > 3\n"
            "        print(\"A\")\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Missing if condition",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if then\n"
            "        print(\"A\")\n"
            "    else\n"
            "        print(\"B\")\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Missing while condition",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    while do\n"
            "        print(\"A\")\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Missing else branch",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if 5 > 3 then\n"
            "        print(\"A\")\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },
            {
            "Function with explicit return type",
            "import ifj26.*\n"
            "def getNumber(): Int = 42\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function with inferred return type",
            "import ifj26.*\n"
            "def getNumber() = 42\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function with multiple parameters",
            "import ifj26.*\n"
            "def calculate(a: Int, b: Int, c: Int): Int = a + b * c\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function with different parameter types",
            "import ifj26.*\n"
            "def combine(a: Int, b: Double, c: String): Unit =\n"
            "    print(a)\n"
            "    print(b)\n"
            "    print(c)\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Multiple function definitions",
            "import ifj26.*\n"
            "def first(): Int = 1\n"
            "def second(): Int = 2\n"
            "def third(): Int = 3\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Main annotation on same line as definition",
            "import ifj26.*\n"
            "@main def run(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Main function with different name",
            "import ifj26.*\n"
            "@main\n"
            "def runProgram(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function with nested arithmetic expression",
            "import ifj26.*\n"
            "def calculate(a: Int): Int = (a + 5) * (a - 2)\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Expression with multiple parentheses",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = ((1 + 2) * (3 + 4))\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Expression with unary minus",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = -10\n"
            "    val y: Int = -x\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Expression with unary plus",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = +10\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Expression with subtraction and division",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = 100 - 20 / 5\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Expression with equality operator",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if 10 == 10 then\n"
            "        print(1)\n"
            "    else\n"
            "        print(0)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Expression with inequality operator",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if 10 != 20 then\n"
            "        print(1)\n"
            "    else\n"
            "        print(0)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Expression with less than or equal operator",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if 5 <= 10 then\n"
            "        print(1)\n"
            "    else\n"
            "        print(0)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Expression with greater than or equal operator",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if 10 >= 5 then\n"
            "        print(1)\n"
            "    else\n"
            "        print(0)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Expression with string concatenation",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val text: String = \"Hello\" + \" World\"\n"
            "    print(text)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Expression with floating point literals",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Double = 3.14\n"
            "    val y: Double = 2.5\n"
            "    val z: Double = x * y + 1.5\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function call with literal arguments",
            "import ifj26.*\n"
            "def calculate(a: Int, b: Int): Int = a + b\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val result: Int = calculate(10, 20)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function call with no arguments",
            "import ifj26.*\n"
            "def getValue(): Int = 42\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val result: Int = getValue()\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function call in assignment",
            "import ifj26.*\n"
            "def getValue(): Int = 42\n"
            "@main\n"
            "def main(): Unit =\n"
            "    var result: Int = 0\n"
            "    result = getValue()\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Return with function call",
            "import ifj26.*\n"
            "def getValue(): Int = 42\n"
            "def wrapper(): Int =\n"
            "    return getValue()\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Return without expression",
            "import ifj26.*\n"
            "def stop(): Unit =\n"
            "    return\n"
            "@main\n"
            "def main(): Unit =\n"
            "    stop()\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Multiple assignments in one block",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    var x: Int = 1\n"
            "    x = 2\n"
            "    x = 3\n"
            "    x = x + 1\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Nested if inside if-else",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if 10 > 5 then\n"
            "        if 8 > 3 then\n"
            "            if 6 > 2 then\n"
            "                print(1)\n"
            "            else\n"
            "                print(2)\n"
            "        else\n"
            "            print(3)\n"
            "    else\n"
            "        print(4)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Nested while inside while",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    var x: Int = 0\n"
            "    while x < 10 do\n"
            "        var y: Int = 0\n"
            "        while y < 10 do\n"
            "            y = y + 1\n"
            "        x = x + 1\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function definition without parentheses",
            "import ifj26.*\n"
            "def getValue: Int = 42\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Variable declaration with Unit type",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val result: Unit = ()\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Missing function name",
            "import ifj26.*\n"
            "def (): Int = 42\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Missing parameter type",
            "import ifj26.*\n"
            "def calculate(a): Int = 42\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Missing parameter name",
            "import ifj26.*\n"
            "def calculate(: Int): Int = 42\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Missing closing parenthesis in function definition",
            "import ifj26.*\n"
            "def calculate(a: Int: Int = 42\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Missing function return type",
            "import ifj26.*\n"
            "def calculate(): = 42\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Missing assignment expression",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    var x: Int = 10\n"
            "    x =\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Missing variable name",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val : Int = 10\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Missing initializer expression",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int =\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Missing closing parenthesis in function call",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    print(10\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Missing right operand",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = 10 +\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },
                {
            "Function with String return type",
            "import ifj26.*\n"
            "def getText(): String = \"Hello\"\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function with Double return type",
            "import ifj26.*\n"
            "def getValue(): Double = 3.14\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function with Unit return type and expression body",
            "import ifj26.*\n"
            "def doNothing(): Unit = ()\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function with one parameter",
            "import ifj26.*\n"
            "def square(x: Int): Int = x * x\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function with String parameter",
            "import ifj26.*\n"
            "def greet(name: String): String = \"Hello \" + name\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function with Double parameter",
            "import ifj26.*\n"
            "def multiply(x: Double): Double = x * 2.5\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function with Unit parameter",
            "import ifj26.*\n"
            "def process(value: Unit): Unit =\n"
            "    print(value)\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function with block body and final expression",
            "import ifj26.*\n"
            "def calculate(x: Int): Int =\n"
            "    val result: Int = x * 2\n"
            "    result + 1\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function with several local declarations",
            "import ifj26.*\n"
            "def calculate(): Int =\n"
            "    val a: Int = 10\n"
            "    val b: Int = 20\n"
            "    val c: Int = 30\n"
            "    a + b + c\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Main function with different identifier",
            "import ifj26.*\n"
            "@main\n"
            "def application(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },
                {
            "Long addition expression",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = 1 + 2 + 3 + 4 + 5\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Long multiplication expression",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = 2 * 3 * 4 * 5\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Mixed arithmetic operators",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = 10 + 5 * 3 - 8 / 2\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Nested unary minus",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = --10\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Unary minus before parentheses",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = -(10 + 5)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Unary operators with multiplication",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = -5 * -3\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Deeply nested parentheses",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = (((((10 + 5)))))\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Parentheses around individual operands",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = (10) + (20) * (30)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Subtraction associativity",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = 20 - 10 - 5\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Division associativity",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = 100 / 10 / 2\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "String concatenation with parentheses",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val text: String = (\"Hello\" + \" \") + \"World\"\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Comparison with arithmetic expression",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if 2 + 3 * 4 > 10 then\n"
            "        print(1)\n"
            "    else\n"
            "        print(0)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Comparison with parenthesized expressions",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if (10 + 5) > (3 * 2) then\n"
            "        print(1)\n"
            "    else\n"
            "        print(0)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "String comparison",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if \"abc\" < \"xyz\" then\n"
            "        print(1)\n"
            "    else\n"
            "        print(0)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Equality comparison with parentheses",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if (10 + 5) == 15 then\n"
            "        print(1)\n"
            "    else\n"
            "        print(0)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Unit literal as standalone statement",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    ()\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Unit literal as function argument",
            "import ifj26.*\n"
            "def process(value: Unit): Unit = print(value)\n"
            "@main\n"
            "def main(): Unit =\n"
            "    process(())\n"
            "    return\n",
            ERR_NONE,
            false
        },
                {
            "Inferred String variable type",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val message = \"Hello\"\n"
            "    print(message)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Inferred Double variable type",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val number = 3.14159\n"
            "    print(number)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Inferred Unit variable type",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val result = ()\n"
            "    print(result)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Mutable String variable",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    var message: String = \"first\"\n"
            "    message = \"second\"\n"
            "    print(message)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Mutable Double variable",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    var number: Double = 1.5\n"
            "    number = 2.5\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Multiple variables with similar names",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val value: Int = 1\n"
            "    val value2: Int = 2\n"
            "    val value3: Int = 3\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Variable names with underscores",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val first_value: Int = 10\n"
            "    val second_value: Int = 20\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function call with String argument",
            "import ifj26.*\n"
            "def greet(name: String): Unit = print(name)\n"
            "@main\n"
            "def main(): Unit =\n"
            "    greet(\"Marco\")\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function call with Double argument",
            "import ifj26.*\n"
            "def display(value: Double): Unit = print(value)\n"
            "@main\n"
            "def main(): Unit =\n"
            "    display(3.14)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function call with Unit argument",
            "import ifj26.*\n"
            "def display(value: Unit): Unit = print(value)\n"
            "@main\n"
            "def main(): Unit =\n"
            "    display(())\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Several function calls in one block",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    print(1)\n"
            "    print(2)\n"
            "    print(3)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function call as final function body statement",
            "import ifj26.*\n"
            "def display(): Unit = print(\"Hello\")\n"
            "def wrapper(): Unit = display()\n"
            "@main\n"
            "def main(): Unit =\n"
            "    wrapper()\n"
            "    return\n",
            ERR_NONE,
            false
        },
                {
            "If with Unit literal in first branch",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if 1 < 2 then\n"
            "        ()\n"
            "    else\n"
            "        print(0)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "If with Unit literal in second branch",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if 1 > 2 then\n"
            "        print(0)\n"
            "    else\n"
            "        ()\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "While with Unit literal body",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    while 1 > 2 do\n"
            "        ()\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "If after while loop",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    var x: Int = 0\n"
            "    while x < 5 do\n"
            "        x = x + 1\n"
            "    if x == 5 then\n"
            "        print(x)\n"
            "    else\n"
            "        print(0)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "While after if-else",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    var x: Int = 0\n"
            "    if x == 0 then\n"
            "        x = 1\n"
            "    else\n"
            "        x = 2\n"
            "    while x < 5 do\n"
            "        x = x + 1\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Multiple sequential if-else statements",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if 1 < 2 then\n"
            "        print(1)\n"
            "    else\n"
            "        print(2)\n"
            "    if 3 < 4 then\n"
            "        print(3)\n"
            "    else\n"
            "        print(4)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Multiple sequential while loops",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    var x: Int = 0\n"
            "    while x < 2 do\n"
            "        x = x + 1\n"
            "    while x < 4 do\n"
            "        x = x + 1\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function call inside if branch",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if 1 < 2 then\n"
            "        print(\"yes\")\n"
            "    else\n"
            "        print(\"no\")\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Function call inside while body",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    var x: Int = 0\n"
            "    while x < 3 do\n"
            "        print(x)\n"
            "        x = x + 1\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Return inside if branch",
            "import ifj26.*\n"
            "def calculate(x: Int): Int =\n"
            "    if x > 0 then\n"
            "        return x\n"
            "    else\n"
            "        return 0\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Return inside while body",
            "import ifj26.*\n"
            "def findValue(): Int =\n"
            "    while 1 < 2 do\n"
            "        return 10\n"
            "    return 0\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Nested blocks with declarations",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if 1 < 2 then\n"
            "        val a: Int = 1\n"
            "        if a > 0 then\n"
            "            val b: Int = 2\n"
            "            print(b)\n"
            "        else\n"
            "            print(a)\n"
            "    else\n"
            "        print(0)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Block with blank lines",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = 1\n"
            "\n"
            "    val y: Int = 2\n"
            "\n"
            "    print(x)\n"
            "    print(y)\n"
            "    return\n",
            ERR_NONE,
            false
        },
                {
            "Missing def keyword",
            "import ifj26.*\n"
            "@main\n"
            "main(): Unit =\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Missing function body",
            "import ifj26.*\n"
            "def helper(): Int =\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Missing equals in function definition",
            "import ifj26.*\n"
            "def helper(): Int 42\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Missing opening parenthesis in function definition",
            "import ifj26.*\n"
            "def helper a: Int): Int = 42\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Missing comma between parameters",
            "import ifj26.*\n"
            "def helper(a: Int b: Int): Int = a + b\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Trailing comma in parameters without newline",
            "import ifj26.*\n"
            "def helper(a: Int,): Int = a\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Double comma between parameters",
            "import ifj26.*\n"
            "def helper(a: Int,, b: Int): Int = a + b\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Missing closing parenthesis in main definition",
            "import ifj26.*\n"
            "@main\n"
            "def main(: Unit =\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Missing type after parameter colon",
            "import ifj26.*\n"
            "def helper(a:): Int = 42\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Missing return expression in single-line function",
            "import ifj26.*\n"
            "def helper(): Int =\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Invalid token after function body",
            "import ifj26.*\n"
            "def helper(): Int = 42 43\n"
            "@main\n"
            "def main(): Unit =\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },
                {
            "Expression with missing left operand",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = * 10\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Expression with two consecutive binary operators",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = 10 + * 5\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Expression with missing closing parenthesis",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = (10 + 5\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Expression with missing opening parenthesis",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = 10 + 5)\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Expression with empty parentheses",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = ( ) + 5\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Expression with repeated equality operators",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if 1 == 2 == 3 then\n"
            "        print(1)\n"
            "    else\n"
            "        print(0)\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Expression with chained relational operators",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if 1 < 2 < 3 then\n"
            "        print(1)\n"
            "    else\n"
            "        print(0)\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Expression with chained inequality operators",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if 1 != 2 != 3 then\n"
            "        print(1)\n"
            "    else\n"
            "        print(0)\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Expression with missing unary operand",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = -\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Expression with only binary operator",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int = +\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },
                {
            "Variable declaration missing val or var",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    x: Int = 10\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Variable declaration missing colon type",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: = 10\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Variable declaration with missing equals",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    val x: Int 10\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Function call with missing argument",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    print(,)\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Function call with missing closing parenthesis",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    print(10\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Function call with double comma",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    print(10,, 20)\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Function call with trailing comma on same line",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    print(10,)\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Function call with expression argument",
            "import ifj26.*\n"
            "def add(a: Int): Int = a\n"
            "@main\n"
            "def main(): Unit =\n"
            "    add(1 + 2)\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Function call with missing function name",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    (10)\n"
            "    return\n",
            ERR_NONE,
            false
        },

        {
            "Assignment with missing right side",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    var x: Int = 10\n"
            "    x =\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Assignment with missing identifier",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    = 10\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },
                {
            "If missing condition",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if then\n"
            "        print(1)\n"
            "    else\n"
            "        print(0)\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "If missing then keyword",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if 1 < 2\n"
            "        print(1)\n"
            "    else\n"
            "        print(0)\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "If missing else keyword",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if 1 < 2 then\n"
            "        print(1)\n"
            "    print(0)\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "If with missing else block",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if 1 < 2 then\n"
            "        print(1)\n"
            "    else\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "While missing condition",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    while do\n"
            "        print(1)\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "While missing do keyword",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    while 1 < 2\n"
            "        print(1)\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "While missing body",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    while 1 < 2 do\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "If body with incorrect indentation",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    if 1 < 2 then\n"
            "    print(1)\n"
            "    else\n"
            "        print(0)\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "While body with incorrect indentation",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    while 1 < 2 do\n"
            "    print(1)\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Unexpected else without if",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    else\n"
            "        print(1)\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Unexpected then outside if",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    then\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },

        {
            "Unexpected do outside while",
            "import ifj26.*\n"
            "@main\n"
            "def main(): Unit =\n"
            "    do\n"
            "    return\n",
            ERR_SYNTAX,
            false
        },
        

    };

    const size_t test_count = sizeof(tests) / sizeof(tests[0]);
    size_t passed = 0;

    printf("====================================\n");
    printf("          IFJ26 PARSER TESTS        \n");
    printf("====================================\n\n");

    for (size_t i = 0; i < test_count; i++) {
        if (run_parser_test(&tests[i]))
            passed++;
    }

    printf("\n====================================\n");
    printf("Results: %zu / %zu tests passed\n", passed, test_count);
    printf("====================================\n");

    return (passed == test_count) ? EXIT_SUCCESS : EXIT_FAILURE;
}