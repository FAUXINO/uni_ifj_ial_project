/**
 * @file expression.c
 * @brief Hlavní soubor pro precedenční analýzu výrazů.
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 *
 * @author Petr Novák (xnovakp02)
 */

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "error.h"
#include "parser.h"
#include "zasobnik.h"

// Prototypy funkcí pro precedenční analýzu.
void preceden_reduce(Parser *parser, TStack *stack);
ASTNode *preceden_function_call(Parser *parser);
OperatorType token_to_operator(enum TType type);
ASTNode *preceden_term_node(Token *token);
ASTNode *preceden_argument(Parser *parser);
static const char *preceden_member_to_fce(const char *member);

/**
 * @brief Každá hodnota reprezentuje jeden terminál precedenční tabulky. Pořadí
 * hodnot také musí odpovídat řádkům a sloupcům precTable.
 */
typedef enum {
    PRECEDEN_UNARY,
    PRECEDEN_MUL_DIV,
    PRECEDEN_ADD_SUB,
    PRECEDEN_REL,
    PRECEDEN_EQ,
    PRECEDEN_LPAREN,
    PRECEDEN_RPAREN,
    PRECEDEN_ID,
    PRECEDEN_AND,
    PRECEDEN_OR,
    PRECEDEN_NOT,
    PRECEDEN_DOT,
    PRECEDEN_STACK_BOTTOM, /**< konec zasobniku a konec vyrazu na vstupu */
} PrecedenIndex;

/**
 * @brief Typ položky na zásobníku precedenční analýzy.
 */
typedef enum {
    ITEM_TERMINAL,
    ITEM_NETERMINAL,
    ITEM_MARK
} PrecedenItemType; /**<TERMINAL = token ze vstupu, NETERMINAL = zredukovaný
                                           výraz E s AST uzlem, MARK = značka < */

/**
 * @brief Precedenční tabulka pro operátory. Řádek je terminál na vrcholu
 * zásobníku, sloupec terminál na vstupu. < = shift + vložení značky(mark), > =
 * redukce, = = shift bez značky, D = výraz úspěšně zredukován, _ = chyba
 * Přehlednější zobrazení tabulky je v dokumentaci projektu.
 */
static const char precTable[13][13] = {
    //  u+-  */   +-   rel  eq   (    )    id   &&   ||   !  dot  $
    {'<', '>', '>', '>', '>', '<', '>', '<', '>', '>', '<', '<', '>'}, // u+-
    {'<', '>', '>', '>', '>', '<', '>', '<', '>', '>', '<', '<', '>'}, // */
    {'<', '<', '>', '>', '>', '<', '>', '<', '>', '>', '<', '<', '>'}, // +-
    {'<', '<', '<', '_', '>', '<', '>', '<', '>', '>', '<', '<', '>'}, // rel
    {'<', '<', '<', '<', '_', '<', '>', '<', '>', '>', '<', '<', '>'}, // eq
    {'<', '<', '<', '<', '<', '<', '=', '<', '<', '<', '<', '<', '_'}, // (
    {'_', '>', '>', '>', '>', '_', '>', '_', '>', '>', '_', '>', '>'}, // )
    {'_', '>', '>', '>', '>', '_', '>', '_', '>', '>', '_', '>', '>'}, // id
    {'<', '<', '<', '<', '<', '<', '>', '<', '>', '>', '<', '<', '>'}, // &&
    {'<', '<', '<', '<', '<', '<', '>', '<', '<', '>', '<', '<', '>'}, // ||
    {'<', '>', '>', '>', '>', '<', '>', '<', '>', '>', '<', '<', '>'}, // !
    {'_', '_', '_', '_', '_', '_', '_', '=', '_', '_', '_', '_', '_'}, // dot
    {'<', '<', '<', '<', '<', '<', '_', '<', '<', '<', '<', '<', 'D'}, // $
};

/**
 * @brief Struktura položky na zásobníku precedenční analýzy.
 */
typedef struct {
    PrecedenItemType type; /**< Terminál, neterminál, mark. */
    PrecedenIndex index;   /**< Třída terminálu v precTable, používá se jen u terminálů. */
    Token *token;          /**< Vstupní token u terminálu. U neterminálů a značek je
                                              NULL. */
    ASTNode *node;         /**< Uzel u neterminálu, má ho i terminál vzniklý z FUNEXP. */
} PrecedenItem;

/**
 * @brief Funkce pro vložení položky na vrchol zásobníku precedenční analýzy.
 * @param stack Ukazatel na zásobník.
 * @param type Typ položky (terminál, neterminál, značka).
 * @param index Třída terminálu v precTable, používá se jen u terminálů.
 * @param token Vstupní token u terminálu. U neterminálů a značek je NULL.
 * @param node Uzel u neterminálu, má ho i terminál vzniklý z FUNEXP.
 */
void preceden_push(TStack *stack, PrecedenItemType type, PrecedenIndex index, Token *token,
                   ASTNode *node) {
    TData data;
    PrecedenItem *item = malloc(sizeof(PrecedenItem));
    if (item == NULL) {
        error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
    }
    item->type = type;
    item->index = index;
    item->token = token;
    item->node = node;
    data.ptr = item;
    push(stack, data);
}

/**
 * @brief Funkce pro získání vrchního terminálu ze zásobníku precedenční
 * analýzy. Přeskakuje neterminály a značky protože terminál nemusí být na
 * vrcholu zásobníku.
 * @param stack Ukazatel na zásobník.
 * @return Ukazatel na vrchní terminál, pokud je na zásobníku, jinak NULL.
 */
PrecedenItem *preceden_top_terminal(TStack *stack) {
    TSElem *elem = stack->top;
    while (elem != NULL) {
        PrecedenItem *item = (PrecedenItem *)elem->data.ptr; // data.ptr je void, musime pretypovat
                                                             // kvuli pristupu k polozkam
        if (item->type == ITEM_TERMINAL)
            return item;
        else
            elem = elem->next;
    }
    return NULL;
}

/**
 * @brief Funkce pro vložení značky < (ITEM_MARK) hned za nejvrchnější terminál,
 * tedy pod neterminály, které nad ním leží.
 * @param stack Ukazatel na zásobník.
 */
void preceden_insert_mark(TStack *stack) {
    TSElem *elem = stack->top;
    TSElem *prev = NULL;

    while (elem != NULL) {
        PrecedenItem *item = (PrecedenItem *)elem->data.ptr;
        if (item->type == ITEM_TERMINAL) {
            break;
        } else {
            prev = elem;
            elem = elem->next;
        }
    }

    PrecedenItem *mark = malloc(sizeof(PrecedenItem));
    if (mark == NULL) {
        error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
    }
    mark->type = ITEM_MARK;
    mark->index = 0;
    mark->token = NULL;
    mark->node = NULL;

    // terminal je na vrcholu, staci push
    if (prev == NULL) {
        TData data;
        data.ptr = mark;
        push(stack, data);
    } else { // nad terminalem lezi neterminal, a proto se znacka musi vlozit
             // doprostred seznamu mezi prev a terminal
        TSElem *newElem = malloc(sizeof(TSElem));
        if (newElem == NULL) {
            error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
        }
        newElem->data.ptr = mark;
        newElem->next = elem;
        prev->next = newElem;
    }
}

/**
 * @brief Funkce pro uvolnění všech položek na zásobníku precedenční analýzy.
 * @param stack Ukazatel na zásobník.
 */
void preceden_dispose(TStack *stack) {
    while (!is_empty(stack)) {
        free(top(stack).ptr);
        pop(stack);
    }
}

/**
 * @brief Funkce pro převod tokenu na třídu terminálu v precTable.
 * @param type Typ tokenu.
 * @return Třída terminálu v precTable. Tokeny které do výrazu nepatří vrací
 * PRECEDEN_STACK_BOTTOM(konec výrazu).
 */
PrecedenIndex token_to_preceden(enum TType type) {
    switch (type) {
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
    case TOKEN_TRUE:
    case TOKEN_FALSE:
        return PRECEDEN_ID;
        break;
    case TOKEN_AND:
        return PRECEDEN_AND;
        break;
    case TOKEN_OR:
        return PRECEDEN_OR;
        break;
    case TOKEN_NOT:
        return PRECEDEN_NOT;
        break;
    case TOKEN_DOT:
        return PRECEDEN_DOT;
        break;
    default:
        return PRECEDEN_STACK_BOTTOM;
        break;
    }
}

// Komentář v parser.h.
ASTNode *preceden_analyze(Parser *parser) {
    TStack stack;
    init_stack(&stack);
    preceden_push(&stack, ITEM_TERMINAL, PRECEDEN_STACK_BOTTOM, NULL,
                  NULL); // dollar na dno

    bool done = false;
    bool expectedOperand = true;
    ASTNode *result = NULL;
    int parenNesting = 0; // pocitadlo zavorek
    while (!done) {
        PrecedenItem *topTerm = preceden_top_terminal(&stack);
        Token *token = peek_at(parser, 0);
        PrecedenIndex input = token_to_preceden(token->type);
        // ) bez paru v tomto vyrazu patri volani funkce FUNEXP, takze ukoncuje
        // vyraz
        if (input == PRECEDEN_RPAREN && parenNesting == 0) {
            input = PRECEDEN_STACK_BOTTOM;
        }
        // + i - jsou unarni, pokud se ceka na operand (zacatek vyrazu, za
        // operatorem nebo za LPAREN)
        if (input == PRECEDEN_ADD_SUB && expectedOperand) {
            input = PRECEDEN_UNARY;
        }

        // volani funkce FUNEXP se zpracuje cele najednou a na zasobnik jde jako
        // terminal id s hotovym AST uzlem.
        if (token->type == TOKEN_IDENTIFIER && peek_at(parser, 1)->type == TOKEN_LPAREN) {
            if (precTable[topTerm->index][PRECEDEN_ID] != '<') {
                syntax_error(parser, "unexpected function call");
            }
            ASTNode *funcNode = preceden_function_call(parser);
            preceden_insert_mark(&stack);
            preceden_push(&stack, ITEM_TERMINAL, PRECEDEN_ID, token, funcNode);
            expectedOperand = false;
            continue;
        }

        switch (precTable[topTerm->index][input]) {
        case '<':
            preceden_insert_mark(&stack);
            preceden_push(&stack, ITEM_TERMINAL, input, token, NULL);
            if (input == PRECEDEN_LPAREN) {
                parenNesting++;
            } else if (input == PRECEDEN_RPAREN) {
                parenNesting--;
            }
            advance(parser);
            if (input == PRECEDEN_ID || input == PRECEDEN_RPAREN) {
                expectedOperand = false;
            } else {
                expectedOperand = true;
            }
            break;
        case '=':
            preceden_push(&stack, ITEM_TERMINAL, input, token, NULL);
            if (input == PRECEDEN_LPAREN) {
                parenNesting++;
            } else if (input == PRECEDEN_RPAREN) {
                parenNesting--;
            }
            advance(parser);
            if (input == PRECEDEN_ID || input == PRECEDEN_RPAREN) {
                expectedOperand = false;
            } else {
                expectedOperand = true;
            }
            break;
        case '>':
            preceden_reduce(parser, &stack);
            break;
        case 'D': {
            PrecedenItemType topItem = ((PrecedenItem *)top(&stack).ptr)->type;
            if (topItem == ITEM_NETERMINAL) {
                done = true;
                result = ((PrecedenItem *)top(&stack).ptr)->node;
            } else {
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
    return result;
}

/**
 * @brief Funkce pro zjištění, zda je daný index terminálem v precTable, který
 * reprezentuje operátor. Platí jen pro binární operátory.
 * @param index Index terminálu v precTable.
 * @return Vrací true, pokud je terminál operátorem, jinak false.
 */
bool precenden_is_operator(PrecedenIndex index) {
    return index == PRECEDEN_MUL_DIV || index == PRECEDEN_ADD_SUB || index == PRECEDEN_REL ||
           index == PRECEDEN_EQ || index == PRECEDEN_AND || index == PRECEDEN_OR;
}

/**
 * @brief Funkce pro redukci položek na zásobníku precedenční analýzy. Redukuje
 * podle pravidel 1-19.
 * @param parser Ukazatel na strukturu parseru.
 * @param stack Ukazatel na zásobník precedenční analýzy.
 */
void preceden_reduce(Parser *parser, TStack *stack) {
    int i = 0;
    PrecedenItem *arr[3]; // maximalne 3 polozky na redukci, jinak chyba
    while (true) {
        PrecedenItem *item = (PrecedenItem *)top(stack).ptr;
        pop(stack);
        if (item->type == ITEM_MARK) {
            free(item);
            break;
        } else if (i == 3) {
            syntax_error(parser, "too many items to reduce");
        }

        arr[i] = item;
        i++;
    }

    // arr[0] je posledni(prava) polozka handle a arr[i-1] první(leva), protoze
    // se vybiraji ze zasobniku odshora
    ASTNode *newNode = NULL;
    if (i == 1 && arr[0]->type == ITEM_TERMINAL && arr[0]->index == PRECEDEN_ID) // rule 14
    {
        // terminal z volani funkce FUNEXP ma uz hotovy AST uzel, ostatni se
        // prevedou z tokenu na AST uzel.
        if (arr[0]->node != NULL) {
            newNode = arr[0]->node;
        } else {
            newNode = preceden_term_node(arr[0]->token);
        }

    } else if (i == 3 && arr[2]->type == ITEM_NETERMINAL && arr[1]->index == PRECEDEN_DOT &&
               arr[0]->index == PRECEDEN_ID) // rule 19
    {
        // kontrola TOKEN_IDENTIFIER brani zapisu x.5 nebo x.true, protoze
        // PRECEDEN_ID zahrnuje vsechny literaly
        if (arr[0]->token->type != TOKEN_IDENTIFIER) {
            syntax_error(parser, "expected member name after dot");
        }
        newNode = create_ast_node(NODE_FUNCTION_CALL, arr[1]->token->line);
        newNode->functionCall.isMember = true;
        newNode->functionCall.name =
            strdup(preceden_member_to_fce(arr[0]->token->tokenData.string));
        if (newNode->functionCall.name == NULL) {
            error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
        }
        nodelist_init(&newNode->functionCall.args);
        nodelist_add(&newNode->functionCall.args, arr[2]->node);
    } else if (i == 3 && arr[2]->type == ITEM_NETERMINAL && arr[1]->type == ITEM_TERMINAL &&
               precenden_is_operator(arr[1]->index) &&
               arr[0]->type == ITEM_NETERMINAL) // rule 3-12, 16-17
    {
        newNode = create_ast_node(NODE_BINARY_OP, arr[1]->token->line);
        newNode->binaryOp.left = arr[2]->node;
        newNode->binaryOp.right = arr[0]->node;
        newNode->binaryOp.op = token_to_operator(arr[1]->token->type);
    } else if (i == 3 && arr[2]->index == PRECEDEN_LPAREN && arr[1]->type == ITEM_NETERMINAL &&
               arr[0]->index == PRECEDEN_RPAREN) // rule 13
    {
        newNode = arr[1]->node;
    } else if (i == 2 && (arr[1]->index == PRECEDEN_UNARY || arr[1]->index == PRECEDEN_NOT) &&
               arr[0]->type == ITEM_NETERMINAL && arr[1]->type == ITEM_TERMINAL) // rule 1-2, 18
    {
        newNode = create_ast_node(NODE_UNARY_OP, arr[1]->token->line);
        newNode->unaryOp.operand = arr[0]->node;
        if (arr[1]->token->type == TOKEN_MINUS) {
            newNode->unaryOp.op = OP_UNARY_MINUS;
        } else if (arr[1]->token->type == TOKEN_NOT) {
            newNode->unaryOp.op = OP_NOT;
        } else {
            newNode->unaryOp.op = OP_UNARY_PLUS;
        }

    } else if (i == 2 && arr[1]->index == PRECEDEN_LPAREN &&
               arr[0]->index == PRECEDEN_RPAREN) // rule 15
    {
        newNode = create_ast_node(NODE_LITERAL, arr[1]->token->line);
        newNode->dataType = DATA_UNIT;
    } else {
        syntax_error(parser, "invalid reduction");
    }

    for (int j = 0; j < i; j++) {
        free(arr[j]);
    }

    preceden_push(stack, ITEM_NETERMINAL, 0, NULL, newNode);
}

/**
 * @brief Funkce pro zpracování volání funkce(včetně FUNEXP). Předpokládá, že
 * aktuální token je identifikátor a následuje LPAREN.
 * @param parser Ukazatel na strukturu parseru.
 * @return Vrací AST uzel reprezentující volání funkce.
 */
ASTNode *preceden_function_call(Parser *parser) {
    Token *token = expect(parser, TOKEN_IDENTIFIER);
    expect(parser, TOKEN_LPAREN);

    ASTNode *funcNode = create_ast_node(NODE_FUNCTION_CALL, token->line);
    funcNode->functionCall.name = strdup(token->tokenData.string);
    if (funcNode->functionCall.name == NULL) {
        error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
    }
    nodelist_init(&funcNode->functionCall.args);

    if (peek_at(parser, 0)->type == TOKEN_RPAREN) {
        expect(parser, TOKEN_RPAREN);
        return funcNode;
    }

    // AI (Claude): kostra cteni args funkce, pres preceden_argument(prvni
    // argument a smycka pres carky) Kontrola koncove carky dopsana rucne
    // Prompt: "Uprav cteni argumentu v preceden_function_call tak, aby
    // pouzivalo prcden_argument"
    nodelist_add(&funcNode->functionCall.args, preceden_argument(parser));

    while (peek_at(parser, 0)->type == TOKEN_COMMA) {
        advance(parser);
        if (peek_at(parser, 0)->type == TOKEN_RPAREN) {
            if (newline_before_current(parser)) {
                break;
            } else {
                syntax_error(parser, "expected argument after comma");
            }
        }
        nodelist_add(&funcNode->functionCall.args, preceden_argument(parser));
    }

    expect(parser, TOKEN_RPAREN);
    return funcNode;
}

/**
 * @brief Funkce pro převod tokenu na AST uzel reprezentující terminál výrazu.
 * Používá se při redukci pravidla 14.
 * @param token Ukazatel na token.
 * @return Vrací AST uzel reprezentující terminál výrazu. Vrací NODE_IDENTIFIER
 * nebo NODE_LITERAL s odpovídajícími daty.
 */
ASTNode *preceden_term_node(Token *token) {
    switch (token->type) {
    case TOKEN_IDENTIFIER: {
        ASTNode *node = create_ast_node(NODE_IDENTIFIER, token->line);
        node->identifier.name = strdup(token->tokenData.string);
        if (node->identifier.name == NULL) {
            error_exit(ERR_INTERNAL, 0,
                       "Memory allocation failed"); // strdup vola malloc interne,
                                                    // musime zkontrolovat
        }
        return node;
    }
    case TOKEN_INT_LITERAL: {
        ASTNode *node = create_ast_node(NODE_LITERAL, token->line);
        node->dataType = DATA_INT;
        node->literal.value.intValue = token->tokenData.intLit;
        return node;
    }
    case TOKEN_DOUBLE_LITERAL: {
        ASTNode *node = create_ast_node(NODE_LITERAL, token->line);
        node->dataType = DATA_DOUBLE;
        node->literal.value.doubleValue = token->tokenData.doubleLit;
        return node;
    }
    case TOKEN_STRING_LITERAL: {
        ASTNode *node = create_ast_node(NODE_LITERAL, token->line);
        node->dataType = DATA_STRING;
        node->literal.value.stringValue = strdup(token->tokenData.string);
        if (node->literal.value.stringValue == NULL) {
            error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
        }
        return node;
    }
    case TOKEN_TRUE:
    case TOKEN_FALSE: {
        ASTNode *node = create_ast_node(NODE_LITERAL, token->line);
        node->dataType = DATA_BOOL;
        if (token->type == TOKEN_TRUE) {
            node->literal.value.boolValue = true;
        } else {
            node->literal.value.boolValue = false;
        }
        return node;
    }
    default:
        error_exit(ERR_INTERNAL, 0, "Invalid token type for term node");
        return NULL; // kvuli warningu, ale nikdy by se nemelo dostat sem
    }
}

/**
 * @brief Funkce pro převod tokenu na typ binárního operátoru v AST. Používá se
 * při redukci pravidel 3-12, 16-17.
 * @param type Typ tokenu.
 * @return Vrací typ operátoru v AST. Pokud token není operátor, vyvolá chybu.
 */
OperatorType token_to_operator(enum TType type) {
    switch (type) {
    case TOKEN_PLUS:
        return OP_ADD;
    case TOKEN_MINUS:
        return OP_SUB;
    case TOKEN_MUL:
        return OP_MUL;
    case TOKEN_DIV:
        return OP_DIV;
    case TOKEN_LSSR:
        return OP_LSSR;
    case TOKEN_LSSREQL:
        return OP_LSSREQL;
    case TOKEN_GRTR:
        return OP_GRTR;
    case TOKEN_GRTREQL:
        return OP_GRTREQL;
    case TOKEN_EQL:
        return OP_EQL;
    case TOKEN_NEQL:
        return OP_NEQL;
    case TOKEN_AND:
        return OP_AND;
    case TOKEN_OR:
        return OP_OR;
    default:
        error_exit(ERR_INTERNAL, 0, "Invalid token type for operator");
        return 0; // kvuli warningu, ale nikdy by se nemelo dostat sem
    }
}

/**
 * @brief Funkce pro převod názvu člena na název funkce. Používá se při redukci
 * pravidla 19.
 * @param member Název člena.
 * @return Vrací název funkce odpovídající členu. Pokud člen není podporován,
 * vrací původní název člena.
 */
static const char *preceden_member_to_fce(const char *member) {
    if (strcmp(member, "toString") == 0) {
        return "toStr";
    } else if (strcmp(member, "toInt") == 0) {
        return "toInt";
    } else if (strcmp(member, "floor") == 0) {
        // $ nemuze byt v identifikatoru, takze interni $floor nekoliduje s
        // uzivatelskou funkci floor
        return "$floor";
    } else if (strcmp(member, "length") == 0) {
        return "strLength";
    }
    return member;
}

/**
 * @brief Funkce pro zpracování argumentu funkce. Používá precedenční analýzu
 * pro zpracování výrazu.
 * @param parser Ukazatel na strukturu parseru.
 * @return Vrací AST uzel reprezentující argument funkce.
 */
ASTNode *preceden_argument(Parser *parser) { return preceden_analyze(parser); }
