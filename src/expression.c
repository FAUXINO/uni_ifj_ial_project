#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include "parser.h"
#include "ast.h"
#include "zasobnik.h"
#include "error.h"

void preceden_reduce(Parser *parser, TStack *stack);
void preceden_function_call(Parser *parser);
bool is_term(enum TType type);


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

void preceden_dispose(TStack *stack)
{
    while(!IsEmpty(stack))
    {
        free(Top(stack).ptr);
        Pop(stack);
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

void preceden_analyze(Parser *parser)
{
    if(peek_at(parser, 0)->type == TOKEN_IDENTIFIER && peek_at(parser, 1)->type == TOKEN_LPAREN)
    {
        preceden_function_call(parser);
        return;
    }


    TStack stack;
    InitStack(&stack);
    preceden_push(&stack, ITEM_TERMINAL, PRECEDEN_STACK_BOTTOM, NULL, NULL); //dollar na dno

    bool done = false;
    bool expectedOperand = true;
    while(!done)
    {
        PrecedenItem *topTerm = preceden_top_terminal(&stack);
        Token *token = peek_at(parser, 0);
        PrecedenIndex input = token_to_preceden(token->type);
        if(input == PRECEDEN_ADD_SUB && expectedOperand)
        {
            input = PRECEDEN_UNARY;
        }
        
        switch (precTable[topTerm->index][input])
        {
        case '<':
            preceden_insert_mark(&stack);
            preceden_push(&stack, ITEM_TERMINAL, input, token, NULL);
            advance(parser);
            if(input == PRECEDEN_ID || input == PRECEDEN_RPAREN)
            {
                expectedOperand = false;
            }
            else
            {
                expectedOperand = true;
            }
            break;
        case '=':
            preceden_push(&stack, ITEM_TERMINAL, input, token, NULL);
            advance(parser);
            if(input == PRECEDEN_ID || input == PRECEDEN_RPAREN)
            {
                expectedOperand = false;
            }
            else
            {
                expectedOperand = true;
            }
            break;
        case '>':
            preceden_reduce(parser, &stack);
            break;
        case 'D':
        {
            PrecedenItemType topItem = ((PrecedenItem *)Top(&stack).ptr)->type;
            if (topItem == ITEM_NETERMINAL)
            {
                done = true;
            }
            else
            {
                syntax_error(parser, "invalid expression");
            }
            break;
        }
        default:
            syntax_error(parser, "unexpected token");
            break;
        }
    }

    preceden_dispose(&stack);
    
}

bool precenden_is_operator(PrecedenIndex index)
{
    return index == PRECEDEN_MUL_DIV || index == PRECEDEN_ADD_SUB || index == PRECEDEN_REL || index == PRECEDEN_EQ;
}

void preceden_reduce(Parser *parser, TStack *stack)
{
    int i = 0;
    PrecedenItem *arr[3]; //maximalne 3 polozky na redukci, jinak chyba
    while(true)
    {
        PrecedenItem *item = (PrecedenItem *)Top(stack).ptr;
        Pop(stack);
        if (item->type == ITEM_MARK)
        {
            free(item);
            break;
        }
        else if (i == 3)
        {
            syntax_error(parser, "too many items to reduce");
        }

        arr[i] = item;
        i++;
        
    }

    ASTNode *newNode = NULL;
    if (i == 1 && arr[0]->type == ITEM_TERMINAL && arr[0]->index == PRECEDEN_ID) //rule 14
    {
        //TODO ast uzel vytvorit
    }
    else if(i == 3 && arr[2]->type == ITEM_NETERMINAL && arr[1]->type == ITEM_TERMINAL && precenden_is_operator(arr[1]->index) && arr[0]->type == ITEM_NETERMINAL) //rule 3-12
    {
        //TODO ast uzel vytvorit
    }
    else if(i == 3 && arr[2]->index == PRECEDEN_LPAREN && arr[1]->type == ITEM_NETERMINAL && arr[0]->index == PRECEDEN_RPAREN) //rule 13
    {
        //TODO ast uzel vytvorit
    }
    else if(i == 2 && arr[1]->index == PRECEDEN_UNARY && arr[0]->type == ITEM_NETERMINAL && arr[1]->type == ITEM_TERMINAL) //rule 1-2
    {
        //TODO ast uzel vytvorit
    }
    else
    {
        syntax_error(parser, "invalid reduction");
    }

    for (int j = 0; j < i; j++)
    {
        free(arr[j]);
    }
    
    preceden_push(stack, ITEM_NETERMINAL, 0, NULL, newNode);
}

bool is_term(enum TType type)
{
    return type == TOKEN_IDENTIFIER || type == TOKEN_INT_LITERAL || type == TOKEN_DOUBLE_LITERAL || type == TOKEN_STRING_LITERAL;
}

void preceden_function_call(Parser *parser)
{
    expect(parser, TOKEN_IDENTIFIER);
    expect(parser, TOKEN_LPAREN);
    if (peek_at(parser, 0)->type == TOKEN_RPAREN)
    {
        expect(parser, TOKEN_RPAREN);
        return;
    }
    else if(!is_term(peek_at(parser,0)->type))
    {
        syntax_error(parser, "expected argument");  
    }
    advance(parser);

    while (peek_at(parser, 0)->type == TOKEN_COMMA)
    {
        advance(parser);
        //TODO trail comma
        if(!is_term(peek_at(parser,0)->type))
        {
            syntax_error(parser, "expected argument");  
        }
        advance(parser);
    }

    expect(parser, TOKEN_RPAREN);

        
}

