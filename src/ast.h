/**
 * @file ast.h
 * @brief Hlavní soubor pro AST(abstraktní syntaktický strom).
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 *
 * @author Petr Novák (xnovakp02)
 */

#ifndef AST_H
#define AST_H
#include <stdbool.h>
#include <stddef.h>

#include "types.h"

/**
 * @brief Typ operátoru v AST. Používá se pro binární a unární operátory.
 */
typedef enum {
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_LSSR,
    OP_LSSREQL,
    OP_GRTR,
    OP_GRTREQL,
    OP_EQL,
    OP_NEQL,
    OP_UNARY_PLUS,
    OP_UNARY_MINUS,
    OP_NOT,
    OP_AND,
    OP_OR
} OperatorType;

/**
 * @brief Typ uzlu v AST. Každý typ uzlu reprezentuje jiný prvek jazyka.
 * Podle kind se pozná, která položka unie v ASTNode je platná.
 */
typedef enum {
    // programova struktura
    NODE_PROGRAM,
    NODE_FUNCTION,
    NODE_BLOCK,
    NODE_DECLARATION,
    NODE_ASSIGNMENT,
    NODE_IF,
    NODE_WHILE,
    NODE_RETURN,
    NODE_EXPRESSION, // vyraz pouzity jako samostatny prikaz, for example
                     // print();
    // vyrrazy
    NODE_BINARY_OP,
    NODE_UNARY_OP,
    NODE_LITERAL,
    NODE_IDENTIFIER,
    NODE_FUNCTION_CALL,

} KindOfNode;

typedef struct ASTNode ASTNode;

/**
 * @brief Struktura pro seznam uzlů AST. Používá se pro seznam funkcí, příkazů a
 * argumentů.
 */
typedef struct {
    ASTNode **items; /**< Pole ukazatelů na uzly AST.*/
    size_t size;     /**< Počet uzlů.*/
    size_t capacity; /**< Velikost alokovaného pole. Když se zaplní nodelist_add
                                            ho zvětší. */
} Nodelist;

/**
 * @brief Struktura pro parametr funkce. Obsahuje jméno a typ parametru.
 */
typedef struct {
    char *name;    /**< Jméno parametru. */
    DataType type; /**< Datový typ parametru. */
} Parameter;

/**
 * @brief Struktura pro uzel AST. Obsahuje typ uzlu, datový typ, číslo řádku a
 * unii pro různé typy uzlů.
 */
struct ASTNode {
    DataType dataType; /**< Datový typ uzlu(u literalů parser, jinak semantika). */
    KindOfNode kind;   /**< Typ uzlu určující platnou položku unie. */
    int lineNum;       /**< Číslo řádku, na kterém se uzel nachází. */

    // AI (Claude): Navrh struktury unionu pro AST
    // Prompt (priblizne zneni): "Navrhni mi strukturu unionu pro uzly AST,
    // která bude obsahovat všechny možné typy uzlů."
    union {
        // struktura
        struct {
            OperatorType op;
            ASTNode *left;
            ASTNode *right;
        } binaryOp;
        struct {
            OperatorType op;
            ASTNode *operand;
        } unaryOp;
        struct {
            union {
                int intValue;
                double doubleValue;
                char *stringValue;
                bool boolValue;
            } value;
        } literal;
        struct {
            char *name;
        } identifier;
        struct {
            char *name;
            Nodelist args;
            bool isMember; /**< true, pokud se jedná o volání z teckove
                                              notace(VALMEM) */
        } functionCall;
        // prrikazy
        struct {
            Nodelist functions;
        } program;
        struct {
            char *name;
            Parameter *params;
            size_t paramCount;
            bool isMain;
            DataType returnType;
            ASTNode *body;
        } function;
        struct {
            Nodelist statements;
        } block;
        struct {
            char *name;
            DataType declaredType;
            ASTNode *initExpression;
            bool isVar;
        } declaration;
        struct {
            char *name;
            ASTNode *expression;
        } assignment;
        struct {
            ASTNode *condition;
            ASTNode *thenBlock;
            ASTNode *elseBlock;
        } ifStatement; // elseBlock muze byt null
        struct {
            ASTNode *condition;
            ASTNode *body;
        } whileStatement;
        struct {
            ASTNode *expression;
        } returnStatement; // expression muze byt null
        struct {
            ASTNode *expression;
        } expressionStatement;
    };
};

/**
 * @brief Funkce pro vytvoření nového uzlu AST. Uzel se alokuje přes calloc,
 * takže ostatní položky jsou vynulovány na 0/NULL/FALSE.
 * @param kind Typ uzlu.
 * @param lineNum Číslo řádku, na kterém se uzel nachází.
 * @return Ukazatel na nově vytvořený uzel AST.
 */
ASTNode *create_ast_node(KindOfNode kind, int lineNum);

/**
 * @brief Funkce pro inicializaci seznamu uzlů AST. Nastaví velikost a kapacitu
 * na 0. Pole se alokuje až v nodelist_add.
 * @param list Ukazatel na seznam uzlů AST.
 */
void nodelist_init(Nodelist *list);

/**
 * @brief Funkce pro přidání uzlu AST do seznamu. Pokud je seznam plný, zvětší
 * kapacitu. Při prvním přidání alokuje pole pro 8 uzlů, při zaplnění kapacitu
 * 2x.
 * @param list Ukazatel na seznam uzlů AST.
 * @param node Ukazatel na uzel AST, který se má přidat do seznamu.
 */
void nodelist_add(Nodelist *list, ASTNode *node);

/**
 * @brief Funkce pro uvolnění paměti seznamu uzlů AST. Uvolní všechny uzly a
 * pole.
 * @param list Ukazatel na seznam uzlů AST.
 */
void nodelist_free(Nodelist *list);

/**
 * @brief Rekurzivně uvolní uzel AST včetně všech jeho potomků a řetězců. Pro
 * NULL nic nedělá.
 * @param node Ukazatel na uzel AST.
 */
void node_free(ASTNode *node);

#endif