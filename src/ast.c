/**
 * @file ast.c
 * @brief Hlavní soubor pro práci s AST (abstraktní syntaktický strom).
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 *
 * @author Petr Novák (xnovakp02)
 */

#include "ast.h"

#include <stdlib.h>

#include "error.h"
#include "types.h"

// Komentář v ast.h.
ASTNode *create_ast_node(KindOfNode kind, int lineNum) {
    ASTNode *node = calloc(1, sizeof(ASTNode));
    if (node == NULL) {
        error_exit(ERR_INTERNAL, lineNum, "Memory allocation failed");
    }
    node->kind = kind;
    node->lineNum = lineNum;
    node->dataType = DATA_UNKNOWN; // default data type
    return node;
}

// Komentář v ast.h.
void nodelist_init(Nodelist *list) {
    list->items = NULL;
    list->size = 0;
    list->capacity = 0;
}

// Komentář v ast.h.
void nodelist_add(Nodelist *list, ASTNode *node) {
    if (list->size >= list->capacity) {
        if (list->capacity == 0) {
            list->capacity = 8; // libovolne zvolena pocatecni kapacita
        } else {
            list->capacity *= 2; // kdyz neni dostatek mista
        }
        list->items = realloc(list->items,
                              list->capacity * sizeof(ASTNode *)); // zvetsime kapacitu
        if (list->items == NULL) {
            error_exit(ERR_INTERNAL, node->lineNum, "Memory allocation failed");
        }
    }

    list->items[list->size] = node;
    list->size++;
}

// Komentář v ast.h.
void nodelist_free(Nodelist *list) {
    for (size_t i = 0; i < list->size; i++) {
        node_free(list->items[i]);
    }
    free(list->items);
}

// Komentář v ast.h.
void node_free(ASTNode *node) {
    if (node == NULL) {
        return;
    }

    switch (node->kind) {
    case NODE_PROGRAM:
        nodelist_free(&node->program.functions);
        break;
    case NODE_FUNCTION:
        free(node->function.name);
        for (size_t i = 0; i < node->function.paramCount; i++) {
            free(node->function.params[i].name);
        }
        free(node->function.params);
        node_free(node->function.body);
        break;
    case NODE_BLOCK:
        nodelist_free(&node->block.statements);
        break;
    case NODE_DECLARATION:
        free(node->declaration.name);
        node_free(node->declaration.initExpression);
        break;
    case NODE_ASSIGNMENT:
        free(node->assignment.name);
        node_free(node->assignment.expression);
        break;
    case NODE_IF:
        node_free(node->ifStatement.condition);
        node_free(node->ifStatement.thenBlock);
        node_free(node->ifStatement.elseBlock);
        break;
    case NODE_WHILE:
        node_free(node->whileStatement.condition);
        node_free(node->whileStatement.body);
        break;
    case NODE_RETURN:
        node_free(node->returnStatement.expression);
        break;
    case NODE_EXPRESSION:
        node_free(node->expressionStatement.expression);
        break;
    case NODE_BINARY_OP:
        node_free(node->binaryOp.left);
        node_free(node->binaryOp.right);
        break;
    case NODE_UNARY_OP:
        node_free(node->unaryOp.operand);
        break;
    case NODE_LITERAL:
        if (node->dataType == DATA_STRING) {
            free(node->literal.value.stringValue);
        }
        break;
    case NODE_IDENTIFIER:
        free(node->identifier.name);
        break;
    case NODE_FUNCTION_CALL:
        free(node->functionCall.name);
        nodelist_free(&node->functionCall.args);
        break;
    default:
        break;
    }

    free(node);
}