/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autor: Jan Blaška (xblaskj00)
 */

#include "codegen.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "error.h"
typedef struct ScopeEntry {
    char *orig;
    char *unique;
} ScopeEntry;

static void gen_expression(ASTNode *expr);
static void gen_statement(ASTNode *stmt);
static void gen_block(ASTNode *block, bool keepResult);
static void gen_function(ASTNode *node);
static void gen_if(ASTNode *stmt, bool keepResult);
static void emit_builtin_functions(void);

static ASTNode *currentFunction;
static ASTNode *currentProgram;

static ScopeEntry *scope = NULL;
static size_t scopeSize = 0;
static size_t scopeCapacity = 0;
static int scopeCounter = 0;

static void scope_push(char *orig, char *unique) {
    if (scopeSize == scopeCapacity) {
        if (scopeCapacity == 0) {
            scopeCapacity = 16;
        } else {
            scopeCapacity *= 2;
        }
        ScopeEntry *tmp = realloc(scope, scopeCapacity * sizeof(ScopeEntry));
        if (tmp == NULL) {
            error_exit(ERR_INTERNAL, 0, "Memory reallocation failed");
        }
        scope = tmp;
    }
    scope[scopeSize].orig = orig;
    scope[scopeSize].unique = unique;

    scopeSize++;
}

static void scope_pop_to(size_t oldSize) {
    while (scopeSize > oldSize) {
        scopeSize--;
        free(scope[scopeSize].orig);
        free(scope[scopeSize].unique);
    }
}

static char *scope_lookup(const char *name) {
    for (size_t i = scopeSize; i > 0; i--) {
        if (strcmp(scope[i - 1].orig, name) == 0) {
            return scope[i - 1].unique;
        }
    }
    return NULL;
}

static void rename_ref(char **namePtr) {
    char *tmp = scope_lookup(*namePtr);
    if (tmp == NULL) {
        return;
    }
    char *copy = strdup(tmp);
    if (copy == NULL) {
        error_exit(ERR_INTERNAL, 0, "Duplication of strings failed");
    }
    free(*namePtr);
    *namePtr = copy;
}

static void rename_vars(ASTNode *node) {
    if (node == NULL) {
        return;
    }
    switch (node->kind) {
    case NODE_BLOCK: {
        size_t tmp = scopeSize;
        for (size_t i = 0; i < node->block.statements.size; i++) {
            rename_vars(node->block.statements.items[i]);
        }
        scope_pop_to(tmp);
        break;
    }
    case NODE_DECLARATION: {
        rename_vars(node->declaration.initExpression);
        char buf[256];
        snprintf(buf, sizeof buf, "%s$%d", node->declaration.name, ++scopeCounter);
        char *forScope = strdup(buf);
        if (forScope == NULL) {
            error_exit(ERR_INTERNAL, 0, "Duplication of strings failed");
        }
        char *forNode = strdup(buf);
        if (forNode == NULL) {
            error_exit(ERR_INTERNAL, 0, "Duplication of strings failed");
        }
        scope_push(node->declaration.name, forScope);
        node->declaration.name = forNode;
        break;
    }
    case NODE_ASSIGNMENT:
        rename_ref(&node->assignment.name);
        rename_vars(node->assignment.expression);
        break;
    case NODE_IDENTIFIER:
        rename_ref(&node->identifier.name);
        break;
    case NODE_IF:
        rename_vars(node->ifStatement.condition);
        rename_vars(node->ifStatement.thenBlock);
        rename_vars(node->ifStatement.elseBlock);
        break;
    case NODE_WHILE:
        rename_vars(node->whileStatement.condition);
        rename_vars(node->whileStatement.body);
        break;
    case NODE_RETURN:
        rename_vars(node->returnStatement.expression);
        break;
    case NODE_EXPRESSION:
        rename_vars(node->expressionStatement.expression);
        break;
    case NODE_BINARY_OP:
        rename_vars(node->binaryOp.left);
        rename_vars(node->binaryOp.right);
        break;
    case NODE_UNARY_OP:
        rename_vars(node->unaryOp.operand);
        break;
    case NODE_FUNCTION_CALL:
        for (size_t i = 0; i < node->functionCall.args.size; i++) {
            rename_vars(node->functionCall.args.items[i]);
        }
        break;
    default:
        break;
    }
}

static void gen_expression_as(ASTNode *expr, DataType target) {
    if (expr == NULL) {
        return;
    }

    gen_expression(expr);
    if (target == DATA_DOUBLE && expr->dataType == DATA_INT) {
        fprintf(stdout, "INT2FLOATS\n");
    }
}

static void emit_builtin_functions(void) {
    /* toStr(Any) -> String */
    fputs("LABEL $builtin$toStr\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@v\n"
          "POPS LF@v\n"
          "DEFVAR LF@t\n"
          "TYPE LF@t LF@v\n"
          "JUMPIFEQ $builtin$toStr$int LF@t string@int\n"
          "JUMPIFEQ $builtin$toStr$float LF@t string@float\n"
          "JUMPIFEQ $builtin$toStr$bool LF@t string@bool\n"
          "JUMPIFEQ $builtin$toStr$nil LF@t string@nil\n"
          "JUMP $builtin$toStr$end\n"
          "LABEL $builtin$toStr$int\n"
          "INT2STR LF@v LF@v\n"
          "JUMP $builtin$toStr$end\n"
          "LABEL $builtin$toStr$float\n"
          "FLOAT2STR LF@v LF@v\n"
          "JUMP $builtin$toStr$end\n"
          "LABEL $builtin$toStr$bool\n"
          "JUMPIFEQ $builtin$toStr$true LF@v bool@true\n"
          "MOVE LF@v string@false\n"
          "JUMP $builtin$toStr$end\n"
          "LABEL $builtin$toStr$true\n"
          "MOVE LF@v string@true\n"
          "JUMP $builtin$toStr$end\n"
          "LABEL $builtin$toStr$nil\n"
          "MOVE LF@v string@()\n"
          "LABEL $builtin$toStr$end\n"
          "PUSHS LF@v\n"
          "POPFRAME\n"
          "RETURN\n",
          stdout);

    /* ord(String s, Int i) -> Int, mimo rozsah -1 */
    fputs("LABEL $builtin$ord\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@i\n"
          "POPS LF@i\n"
          "DEFVAR LF@s\n"
          "POPS LF@s\n"
          "DEFVAR LF@len\n"
          "DEFVAR LF@cond\n"
          "DEFVAR LF@r\n"
          "STRLEN LF@len LF@s\n"
          "LT LF@cond LF@i int@0\n"
          "JUMPIFEQ $builtin$ord$bad LF@cond bool@true\n"
          "LT LF@cond LF@i LF@len\n"
          "JUMPIFEQ $builtin$ord$bad LF@cond bool@false\n"
          "STRI2INT LF@r LF@s LF@i\n"
          "PUSHS LF@r\n"
          "JUMP $builtin$ord$end\n"
          "LABEL $builtin$ord$bad\n"
          "PUSHS int@-1\n"
          "LABEL $builtin$ord$end\n"
          "POPFRAME\n"
          "RETURN\n",
          stdout);

    /* subStr(String s, Int i, Int j) -> String, znaky s[i] .. s[j-1] */
    fputs("LABEL $builtin$subStr\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@j\n"
          "POPS LF@j\n"
          "DEFVAR LF@i\n"
          "POPS LF@i\n"
          "DEFVAR LF@s\n"
          "POPS LF@s\n"
          "DEFVAR LF@len\n"
          "DEFVAR LF@cond\n"
          "DEFVAR LF@res\n"
          "DEFVAR LF@ch\n"
          "DEFVAR LF@k\n"
          "STRLEN LF@len LF@s\n"
          /* kontroly mezí */
          "LT LF@cond LF@i int@0\n"
          "JUMPIFEQ $builtin$subStr$err LF@cond bool@true\n"
          "LT LF@cond LF@j int@0\n"
          "JUMPIFEQ $builtin$subStr$err LF@cond bool@true\n"
          "GT LF@cond LF@i LF@j\n"
          "JUMPIFEQ $builtin$subStr$err LF@cond bool@true\n"
          "LT LF@cond LF@i LF@len\n"
          "JUMPIFEQ $builtin$subStr$err LF@cond bool@false\n"
          "GT LF@cond LF@j LF@len\n"
          "JUMPIFEQ $builtin$subStr$err LF@cond bool@true\n"
          /* skládání výsledku */
          "MOVE LF@res string@\n"
          "MOVE LF@k LF@i\n"
          "LABEL $builtin$subStr$loop\n"
          "LT LF@cond LF@k LF@j\n"
          "JUMPIFEQ $builtin$subStr$done LF@cond bool@false\n"
          "GETCHAR LF@ch LF@s LF@k\n"
          "CONCAT LF@res LF@res LF@ch\n"
          "ADD LF@k LF@k int@1\n"
          "JUMP $builtin$subStr$loop\n"
          "LABEL $builtin$subStr$done\n"
          "PUSHS LF@res\n"
          "POPFRAME\n"
          "RETURN\n"
          "LABEL $builtin$subStr$err\n"
          "EXIT int@40\n",
          stdout);
    fputs("LABEL $builtin$floor\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@i\n"
          "POPS LF@i\n"
          "DEFVAR LF@tmp\n"
          "FLOAT2INT LF@tmp LF@i\n"
          "INT2FLOAT LF@tmp LF@tmp\n"
          "DEFVAR LF@res\n"
          "LT LF@res LF@i LF@tmp\n"
          "JUMPIFEQ $builtin$floor$end LF@res bool@false\n"
          "SUB LF@tmp LF@tmp float@0x1p+0\n"
          "LABEL $builtin$floor$end\n"
          "PUSHS LF@tmp\n"
          "POPFRAME\n"
          "RETURN\n",
          stdout);
}

static bool gen_builtin_call(ASTNode *call) {
    if (call == NULL || call->functionCall.name == NULL) {
        return false;
    }
    const char *name = call->functionCall.name;
    Nodelist *args = &call->functionCall.args;
    if (strcmp(call->functionCall.name, "print") == 0) {
        gen_expression(call->functionCall.args.items[0]);
        fprintf(stdout, "POPS GF@$tmp1\n");
        int n = get_unique_label_id();
        fprintf(stdout, "JUMPIFNEQ $print$val$%d GF@$tmp1 nil@nil\n", n);
        fprintf(stdout, "WRITE string@()\nJUMP $print$end$%d\n", n);
        fprintf(stdout, "LABEL $print$val$%d\nWRITE GF@$tmp1\n", n);
        fprintf(stdout, "LABEL $print$end$%d\nPUSHS nil@nil\n", n);
        return true;
    } else if (strcmp(call->functionCall.name, "readInt") == 0) {
        fprintf(stdout, "READ GF@$tmp1 int\n");
        int n = get_unique_label_id();
        fprintf(stdout, "JUMPIFNEQ $read$ok$%d GF@$tmp1 nil@nil\n", n);
        fprintf(stdout, "MOVE GF@$tmp1 int@0\n");
        fprintf(stdout, "LABEL $read$ok$%d\nPUSHS GF@$tmp1\n", n);
        return true;
    } else if (strcmp(call->functionCall.name, "readBoolean") == 0) {
        fprintf(stdout, "READ GF@$tmp1 bool\n");
        int n = get_unique_label_id();
        fprintf(stdout, "JUMPIFNEQ $read$ok$%d GF@$tmp1 nil@nil\n", n);
        fprintf(stdout, "MOVE GF@$tmp1 bool@false\n");
        fprintf(stdout, "LABEL $read$ok$%d\nPUSHS GF@$tmp1\n", n);
        return true;
    } else if (strcmp(call->functionCall.name, "readDouble") == 0) {
        fprintf(stdout, "READ GF@$tmp1 float\n");
        int n = get_unique_label_id();
        fprintf(stdout, "JUMPIFNEQ $read$ok$%d GF@$tmp1 nil@nil\n", n);
        fprintf(stdout, "MOVE GF@$tmp1 ");
        emit_double_literal(0.0);
        fprintf(stdout, "\n");
        fprintf(stdout, "LABEL $read$ok$%d\nPUSHS GF@$tmp1\n", n);

        return true;
    } else if (strcmp(call->functionCall.name, "readLine") == 0) {
        fprintf(stdout, "READ GF@$tmp1 string\n");
        int n = get_unique_label_id();
        fprintf(stdout, "JUMPIFNEQ $read$ok$%d GF@$tmp1 nil@nil\n", n);
        fprintf(stdout, "MOVE GF@$tmp1 string@\n");
        fprintf(stdout, "LABEL $read$ok$%d\nPUSHS GF@$tmp1\n", n);
        return true;
    } else if (strcmp(call->functionCall.name, "toInt") == 0) {
        gen_expression_as(args->items[0], DATA_DOUBLE);
        fprintf(stdout, "FLOAT2INTS\n");
        return true;
    } else if (strcmp(call->functionCall.name, "chr") == 0) {
        gen_expression(args->items[0]);
        fprintf(stdout, "INT2CHARS\n");
        return true;
    } else if (strcmp(call->functionCall.name, "strLength") == 0) {
        gen_expression(args->items[0]);
        fprintf(stdout, "POPS GF@$tmp1\n");
        fprintf(stdout, "STRLEN GF@$tmp1 GF@$tmp1\n");
        fprintf(stdout, "PUSHS GF@$tmp1\n");
        return true;
    } else if (strcmp(name, "toStr") == 0 || strcmp(name, "ord") == 0 ||
               strcmp(name, "subStr") == 0) {
        for (size_t i = 0; i < args->size; i++) {
            gen_expression(args->items[i]);
        }
        fprintf(stdout, "CALL $builtin$%s\n", name);
        return true;
    } else if (strcmp(call->functionCall.name, "$floor") == 0) {
        for (size_t i = 0; i < args->size; i++) {
            gen_expression_as(args->items[i], DATA_DOUBLE);
        }
        fprintf(stdout, "CALL $builtin$floor\n");
        return true;
    }
    return false;
}

static void gen_predeclare(ASTNode *node) {
    if (node == NULL) {
        return;
    }
    switch (node->kind) {
    case NODE_BLOCK:
        for (size_t i = 0; i < node->block.statements.size; i++) {
            gen_predeclare(node->block.statements.items[i]);
        }
        break;
    case NODE_DECLARATION:
        fprintf(stdout, "DEFVAR LF@%s\n", node->declaration.name);
        break;
    case NODE_IF:
        gen_predeclare(node->ifStatement.thenBlock);
        gen_predeclare(node->ifStatement.elseBlock);
        break;
    case NODE_WHILE:
        gen_predeclare(node->whileStatement.body);
        break;
    default:
        break;
    }
}

static void gen_if(ASTNode *stmt, bool keepResult) {
    if (stmt == NULL) {
        return;
    }
    int n = get_unique_label_id();
    gen_expression(stmt->ifStatement.condition);
    fprintf(stdout, "PUSHS bool@false\nJUMPIFEQS $if$else$%d\n", n);
    gen_block(stmt->ifStatement.thenBlock, keepResult);
    fprintf(stdout, "JUMP $if$end$%d\n", n);
    fprintf(stdout, "LABEL $if$else$%d\n", n);
    if (stmt->ifStatement.elseBlock != NULL) {
        gen_block(stmt->ifStatement.elseBlock, keepResult);
    } else if (keepResult) {
        fprintf(stdout, "PUSHS nil@nil\n");
    }
    fprintf(stdout, "LABEL $if$end$%d\n", n);
}

static void gen_block(ASTNode *block, bool keepResult) {
    if (block == NULL || block->block.statements.size == 0) {
        if (keepResult) {
            fprintf(stdout, "PUSHS nil@nil\n");
            return;
        }
        return;
    }

    for (size_t i = 0; i < block->block.statements.size; i++) {
        ASTNode *stmt = block->block.statements.items[i];
        if (keepResult == false || i != (block->block.statements.size - 1)) {
            gen_statement(stmt);
        } else {
            switch (stmt->kind) {
            case NODE_EXPRESSION:
                gen_expression_as(stmt->expressionStatement.expression,
                                  currentFunction->function.returnType);
                break;
            case NODE_IF:
                gen_if(stmt, true);
                break;
            case NODE_BLOCK:
                gen_block(stmt, true);
                break;
            case NODE_RETURN:
                gen_statement(stmt);
                break;
            default:
                gen_statement(stmt);
                fprintf(stdout, "PUSHS nil@nil\n");
                break;
            }
        }
    }
}

static void gen_statement(ASTNode *stmt) {
    if (stmt == NULL) {
        return;
    }

    switch (stmt->kind) {
    case NODE_BLOCK:
        gen_block(stmt, false);
        break;
    case NODE_DECLARATION:
        if (stmt->declaration.initExpression != NULL) {
            gen_expression_as(stmt->declaration.initExpression, stmt->dataType);
            fprintf(stdout, "POPS LF@%s\n", stmt->declaration.name);
        }
        if (stmt->declaration.initExpression == NULL) {
            fprintf(stdout, "MOVE LF@%s nil@nil\n", stmt->declaration.name);
        }

        break;
    case NODE_ASSIGNMENT:
        gen_expression_as(stmt->assignment.expression, stmt->dataType);
        fprintf(stdout, "POPS LF@%s\n", stmt->assignment.name);
        break;
    case NODE_EXPRESSION:
        gen_expression(stmt->expressionStatement.expression);
        fprintf(stdout, "POPS GF@$trash\n");
        break;
    case NODE_IF: {
        gen_if(stmt, false);
        break;
    }
    case NODE_WHILE: {
        int n = get_unique_label_id();
        fprintf(stdout, "LABEL $while$start$%d\n", n);
        gen_expression(stmt->whileStatement.condition);
        fprintf(stdout, "PUSHS bool@false\n");
        fprintf(stdout, "JUMPIFEQS $while$end$%d\n", n);
        gen_block(stmt->whileStatement.body, false);
        fprintf(stdout, "JUMP $while$start$%d\n", n);
        fprintf(stdout, "LABEL $while$end$%d\n", n);
        break;
    }
    case NODE_RETURN:
        if (stmt->returnStatement.expression != NULL) {
            gen_expression_as(stmt->returnStatement.expression,
                              currentFunction->function.returnType);
        } else {
            fprintf(stdout, "PUSHS nil@nil\n");
        }
        if (currentFunction->function.returnType == DATA_UNIT) {
            fprintf(stdout, "POPS GF@$trash\nPUSHS nil@nil\n");
        }
        fprintf(stdout, "POPFRAME\nRETURN\n");
        break;
    default:
        break;
    }
}

static void gen_expression(ASTNode *expr) {
    if (expr == NULL) {
        return;
    }
    switch (expr->kind) {
    case NODE_LITERAL:
        fprintf(stdout, "PUSHS ");
        switch (expr->dataType) {
        case DATA_INT:
            emit_int_literal(expr->literal.value.intValue);
            break;
        case DATA_BOOL:
            emit_bool_literal(expr->literal.value.boolValue);
            break;
        case DATA_DOUBLE:
            emit_double_literal(expr->literal.value.doubleValue);
            break;
        case DATA_STRING:
            emit_string_literal(expr->literal.value.stringValue);
            break;
        default:
            emit_nil_literal();
        }
        fprintf(stdout, "\n");
        break;
    case NODE_IDENTIFIER:
        fprintf(stdout, "PUSHS LF@%s\n", expr->identifier.name);
        break;
    case NODE_BINARY_OP: {
        if (expr->binaryOp.op == OP_AND) {
            int n = get_unique_label_id();
            gen_expression(expr->binaryOp.left);
            fprintf(stdout, "POPS GF@$tmp1\n");
            fprintf(stdout, "JUMPIFEQ $and$false$%d GF@$tmp1 bool@false\n", n);
            gen_expression(expr->binaryOp.right);
            fprintf(stdout, "JUMP $and$end$%d\n", n);
            fprintf(stdout, "LABEL $and$false$%d\n", n);
            fprintf(stdout, "PUSHS bool@false\n");
            fprintf(stdout, "LABEL $and$end$%d\n", n);
            break;
        }

        if (expr->binaryOp.op == OP_OR) {
            int n = get_unique_label_id();
            gen_expression(expr->binaryOp.left);
            fprintf(stdout, "POPS GF@$tmp1\n");
            fprintf(stdout, "JUMPIFEQ $or$true$%d GF@$tmp1 bool@true\n", n);
            gen_expression(expr->binaryOp.right);
            fprintf(stdout, "JUMP $or$end$%d\n", n);
            fprintf(stdout, "LABEL $or$true$%d\n", n);
            fprintf(stdout, "PUSHS bool@true\n");
            fprintf(stdout, "LABEL $or$end$%d\n", n);
            break;
        }

        if (expr->binaryOp.left->dataType == DATA_DOUBLE ||
            expr->binaryOp.right->dataType == DATA_DOUBLE) {
            gen_expression_as(expr->binaryOp.left, DATA_DOUBLE);
            gen_expression_as(expr->binaryOp.right, DATA_DOUBLE);
        } else {
            gen_expression_as(expr->binaryOp.left, expr->binaryOp.left->dataType);
            gen_expression_as(expr->binaryOp.right, expr->binaryOp.left->dataType);
        }

        switch (expr->binaryOp.op) {
        case OP_ADD:
            if (expr->dataType == DATA_STRING) {
                fprintf(stdout, "POPS GF@$tmp2\n");
                fprintf(stdout, "POPS GF@$tmp1\n");
                fprintf(stdout, "CONCAT GF@$tmp1 GF@$tmp1 GF@$tmp2\n");
                fprintf(stdout, "PUSHS GF@$tmp1\n");
            } else {
                fprintf(stdout, "ADDS\n");
            }
            break;
        case OP_SUB:
            fprintf(stdout, "SUBS\n");
            break;
        case OP_MUL:
            fprintf(stdout, "MULS\n");
            break;
        case OP_DIV:
            if (expr->binaryOp.right->dataType == DATA_INT &&
                expr->binaryOp.left->dataType == DATA_INT) {
                fprintf(stdout, "IDIVS\n");
            } else {
                fprintf(stdout, "DIVS\n");
            }
            break;
        case OP_LSSR:
            fprintf(stdout, "LTS\n");
            break;
        case OP_GRTR:
            fprintf(stdout, "GTS\n");
            break;
        case OP_EQL:
            fprintf(stdout, "EQS\n");
            break;
        case OP_NEQL:
            fprintf(stdout, "EQS\nNOTS\n");
            break;
        case OP_LSSREQL:
            fprintf(stdout, "GTS\nNOTS\n");
            break;
        case OP_GRTREQL:
            fprintf(stdout, "LTS\nNOTS\n");
            break;
        default:
            break;
        }

        break;
    }
    case NODE_UNARY_OP:
        switch (expr->unaryOp.op) {
        case OP_UNARY_PLUS:
            gen_expression(expr->unaryOp.operand);
            break;

        case OP_NOT:
            gen_expression(expr->unaryOp.operand);
            fprintf(stdout, "NOTS\n");
            break;
        case OP_UNARY_MINUS:
            fprintf(stdout, "PUSHS ");
            if (expr->dataType == DATA_INT) {
                emit_int_literal(0);
            } else if (expr->dataType == DATA_DOUBLE) {
                emit_double_literal(0.0);
            }
            fprintf(stdout, "\n");

            gen_expression(expr->unaryOp.operand);
            fprintf(stdout, "SUBS\n");
            break;
        default:
            break;
        }
        break;
    case NODE_FUNCTION_CALL: {
        if (gen_builtin_call(expr)) {
            break;
        }
        ASTNode *callee = NULL;
        for (size_t i = 0; i < currentProgram->program.functions.size; i++) {
            if (strcmp(currentProgram->program.functions.items[i]->function.name,
                       expr->functionCall.name) == 0) {
                callee = currentProgram->program.functions.items[i];
                break;
            }
        }
        for (size_t i = 0; i < expr->functionCall.args.size; i++) {
            if (callee != NULL) {
                gen_expression_as(expr->functionCall.args.items[i],
                                  callee->function.params[i].type);
            } else {
                gen_expression(expr->functionCall.args.items[i]);
            }
        }
        fprintf(stdout, "CALL $%s\n", expr->functionCall.name);
        break;
    }
    default:
        break;
    }
}

static void gen_function(ASTNode *node) {
    if (node == NULL || node->kind != NODE_FUNCTION) {
        return;
    }
    currentFunction = node;
    fprintf(stdout, "LABEL $%s\n", node->function.name);

    fprintf(stdout, "CREATEFRAME\n");
    fprintf(stdout, "PUSHFRAME\n");

    for (size_t i = node->function.paramCount; i > 0; i--) {
        fprintf(stdout, "DEFVAR LF@%s\n", node->function.params[i - 1].name);
        fprintf(stdout, "POPS LF@%s\n", node->function.params[i - 1].name);
    }
    rename_vars(node->function.body);
    gen_predeclare(node->function.body);
    gen_block(node->function.body, true);
    if (node->function.returnType == DATA_UNIT) {
        fprintf(stdout, "POPS GF@$trash\nPUSHS nil@nil\n");
    }

    fprintf(stdout, "POPFRAME\n");
    fprintf(stdout, "RETURN\n");
}

void code_gen(ASTNode *node) {
    currentProgram = node;
    if (node == NULL || node->kind != NODE_PROGRAM) {
        return;
    }
    emit_header();

    fprintf(stdout, "DEFVAR GF@$tmp1\n");
    fprintf(stdout, "DEFVAR GF@$tmp2\n");
    fprintf(stdout, "DEFVAR GF@$trash\n");

    for (size_t i = 0; i < node->program.functions.size; i++) {
        ASTNode *function = node->program.functions.items[i];
        if (function->function.isMain == true) {
            fprintf(stdout, "CALL $%s\n", function->function.name);
            break;
        }
    }
    fprintf(stdout, "CLEARS\n");
    fprintf(stdout, "EXIT int@0\n");

    for (size_t i = 0; i < node->program.functions.size; i++) {
        gen_function(node->program.functions.items[i]);
    }
    emit_builtin_functions();
    free(scope);
    scopeCapacity = 0;
    scopeSize = 0;
    scope = NULL;
}

void emit_header(void) { fprintf(stdout, ".IFJcode26\n"); }

void emit_string_literal(const char *str) {
    if (str == NULL) {
        return;
    }
    fprintf(stdout, "string@");

    for (int i = 0; str[i] != '\0'; i++) {
        unsigned char c = (unsigned char)str[i];

        if (c <= 32 || c == 35 || c == 92 || c >= 127) {
            fprintf(stdout, "\\%03d", c);
        } else {
            fprintf(stdout, "%c", str[i]);
        }
    }
}

void emit_bool_literal(bool value) { fprintf(stdout, "bool@%s", value ? "true" : "false"); }

void emit_int_literal(long long int value) { fprintf(stdout, "int@%lld", value); }

void emit_double_literal(double value) { fprintf(stdout, "float@%a", value); }

static int labelId = 0;
int get_unique_label_id(void) { return ++labelId; }

void emit_nil_literal(void) { fprintf(stdout, "nil@nil"); }
