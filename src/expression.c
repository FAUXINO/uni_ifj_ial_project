#include <stdlib.h>
#include <stdio.h>
#include "parser.h"
#include "ast.h"
#include "zasobnik.h"
#include "error.h"

typedef enum {
    PRECEDEN_UNARY,
    PRECEDEN_MUL_DIV,
    PRECEDEN_ADD_SUB,
    PRECEDEN_REL,
    PRECEDEN_EQ,
    PRECEDEN_LPAREN,
    PRECEDEN_RPAREN,
    PRECEDEN_ID,
    PRECEDEN_STACK_BOTTOM, //konec zasobniku a konec vyrazu na vstupu
}PrecedenIndex;

typedef enum{
    ITEM_TERMINAL,
    ITEM_NETERMINAL,
    ITEM_MARK
}PrecedenItemType;

static const char precTable[9][9] = {
    //u   */   +-   rel   eq   (    )    id   $
    {'<', '>', '>', '>', '>', '<', '>', '<', '>'},
    {'<', '>', '>', '>', '>', '<', '>', '<', '>'},
    {'<', '<', '>', '>', '>', '<', '>', '<', '>'},
    {'<', '<', '<', '_', '>', '<', '>', '<', '>'},
    {'<', '<', '<', '<', '_', '<', '>', '<', '>'},
    {'<', '<', '<', '<', '<', '<', '=', '<', '_'},
    {'_', '>', '>', '>', '>', '_', '>', '_', '>'},
    {'_', '>', '>', '>', '>', '_', '>', '_', '>'},
    {'<', '<', '<', '<', '<', '<', '_', '<', 'D'}
};

typedef struct{
    PrecedenItemType type;
    PrecedenIndex index;
    Token *token;
    ASTNode *node;
}PrecedenItem;

//help funkce pro zasobnik
void preceden_push(TStack *stack, PrecedenItemType type, PrecedenIndex index, Token *token, ASTNode *node)
{
    TData data;
    PrecedenItem *item = malloc(sizeof(PrecedenItem));
    if(item == NULL)
    {
        error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
    }
    item->type = type;
    item->index = index;
    item->token = token;
    item->node = node;
    data.ptr = item;
    Push(stack, data);
}

PrecedenItem *preceden_top_terminal(TStack *stack)
{
    TSElem *elem = stack->top;
    while(elem != NULL)
    {
        PrecedenItem *item = (PrecedenItem *)elem->data.ptr; //data.ptr je void, musime pretypovat kvuli pristupu k polozkam
        if(item->type == ITEM_TERMINAL)
            return item;
        else
            elem = elem->next;
    }
    return NULL;
}

void preceden_insert_mark(TStack *stack)
{
    TSElem *elem = stack->top;
    TSElem *prev = NULL;

    while(elem != NULL)
    {
        PrecedenItem *item = (PrecedenItem *)elem->data.ptr;
        if (item->type == ITEM_TERMINAL)
        {
            break;
        }
        else
        {
            prev = elem;
            elem = elem->next;
        }
    }

    PrecedenItem *mark = malloc(sizeof(PrecedenItem));
    if(mark == NULL)
    {
        error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
    }
    mark->type = ITEM_MARK;
    mark->index = 0;
    mark->token = NULL;
    mark->node = NULL;

    if (prev == NULL)
    {
        TData data;
        data.ptr = mark;
        Push(stack, data);
    }
    else
    {
        TSElem *newElem = malloc(sizeof(TSElem));
        if(newElem == NULL)
        {
            error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
        }
        newElem->data.ptr = mark;
        newElem->next = elem;
        prev->next = newElem;
    }

}

PrecedenIndex token_to_preceden(enum TType type)
{
    switch (type)
    {
    case TOKEN_MUL:
    case TOKEN_DIV:
            return PRECEDEN_MUL_DIV;
        break;
    case TOKEN_PLUS:
    case TOKEN_MINUS:
            return PRECEDEN_ADD_SUB;
        break;
    case TOKEN_LSSR:
    case TOKEN_LSSREQL:
    case TOKEN_GRTR:
    case TOKEN_GRTREQL:
            return PRECEDEN_REL;
        break;
    case TOKEN_EQL:
    case TOKEN_NEQL:
            return PRECEDEN_EQ;
        break;
    case TOKEN_LPAREN:
            return PRECEDEN_LPAREN;
        break;
    case TOKEN_RPAREN:
            return PRECEDEN_RPAREN;
        break;
    case TOKEN_IDENTIFIER:
    case TOKEN_INT_LITERAL:
    case TOKEN_DOUBLE_LITERAL:
    case TOKEN_STRING_LITERAL:
            return PRECEDEN_ID;
        break;
    
    default:
    return PRECEDEN_STACK_BOTTOM;
        break;
    }
}


