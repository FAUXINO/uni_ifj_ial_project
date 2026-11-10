#include <stdlib.h>
#include <stdio.h>
#include "parser.h"
#include "ast.h"
#include "zasobnik.h"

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
void preceden_push(TStack *s, PrecedenItemType type, PrecedenIndex index, Token *token, ASTNode *node)
{
    TData data;
    PrecedenItem *item = malloc(sizeof(PrecedenItem));
    if(item == NULL)
    {
        fprintf(stderr, "Memory allocation error\n");
        exit(99);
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


