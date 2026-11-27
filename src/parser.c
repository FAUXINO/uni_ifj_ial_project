/**
 * @file parser.c
 * @brief Hlavní soubor pro syntaktickou analýzu.
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 *
 * @author Petr Novák (xnovakp02)
 */

#include "parser.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "error.h"
#include "token.h"

// Prototypy funkcí pro syntaktickou analýzu.
// Každá funkce odpovídá jednomu neterminálu v LL gramatice.
// Toto však neplatí pro funkce expression a expression_start, které jsou jen
// pomocné funkce.
bool expression_start(enum TType type);
ASTNode *expression(Parser *parser);
void function_rest(Parser *parser, Nodelist *list);
void prolog(Parser *parser);
ASTNode *program(Parser *parser);
ASTNode *function(Parser *parser);
bool main_opt(Parser *parser);
DataType return_type_opt(Parser *parser);
void main_neterm(Parser *parser);
void newline_opt(Parser *parser);
void parameters(Parser *parser, ASTNode *funcNode);
void parameter_rest(Parser *parser, ASTNode *funcNode);
void parameter_after_comma(Parser *parser, ASTNode *funcNode);
void parameter(Parser *parser, ASTNode *funcNode);
DataType type(Parser *parser);
ASTNode *function_body(Parser *parser);
ASTNode *block(Parser *parser);
void block_statement(Parser *parser, Nodelist *list);
void block_statement_rest(Parser *parser, Nodelist *list);
void simple_line(Parser *parser, Nodelist *list);
void simple_statement_rest(Parser *parser, Nodelist *list);
ASTNode *declaration_var(Parser *parser);
bool var_kind(Parser *parser);
DataType type_opt(Parser *parser);
ASTNode *return_statement(Parser *parser);
ASTNode *expression_opt(Parser *parser);
ASTNode *if_statement(Parser *parser);
ASTNode *while_statement(Parser *parser);
ASTNode *simple_statement(Parser *parser);
ASTNode *assignment(Parser *parser);
ASTNode *expression_statement(Parser *parser);
ASTNode *else_opt(Parser *parser);
ASTNode *else_block(Parser *parser);
void statement_opt(Parser *parser, Nodelist *list);

// Komentář v parser.h.
void advance(Parser *parser) { parser->currentIndex++; }

// Komentář v parser.h.
void syntax_error(Parser *parser, char *message) {
    error_exit(ERR_SYNTAX, peek_at(parser, 0)->line, message);
}

// Komentář v parser.h.
Token *expect(Parser *parser, enum TType expectedType) {
    Token *lookahead = peek_at(parser, 0);

    if (lookahead->type == expectedType) {
        advance(parser);
        return lookahead;
    }

    syntax_error(parser, "unexpected token");
    return NULL;
}

// Komentář v parser.h.
Token *peek_at(Parser *parser, size_t offset) {
    size_t index = parser->currentIndex + offset;

    if (index >= parser->tokens->size) {
        return &parser->tokens->token[parser->tokens->size - 1];
    } else {
        return &parser->tokens->token[index];
    }
}

/**
 * @brief Pravidlo 1: Funkce pro zpracování prologu programu (import ifj26.*).
 * @param parser Ukazatel na strukturu parseru.
 */
void prolog(Parser *parser) {
    expect(parser, TOKEN_IMPORT);
    Token *iden = expect(parser, TOKEN_IDENTIFIER);
    if (strcmp(iden->tokenData.string, "ifj26") != 0) {
        syntax_error(parser, "bad import");
    }
    expect(parser, TOKEN_DOT);
    expect(parser, TOKEN_MUL);
}

/**
 * @brief Pravidlo 2: Funkce pro zpracování programu.
 * @param parser Ukazatel na strukturu parseru.
 * @return Ukazatel na kořen AST.
 */
ASTNode *program(Parser *parser) {
    ASTNode *node = create_ast_node(NODE_PROGRAM, peek_at(parser, 0)->line);
    nodelist_init(&node->program.functions);
    prolog(parser);
    expect(parser, TOKEN_NEWLINE);
    function_rest(parser, &node->program.functions);
    expect(parser, TOKEN_EOF);
    return node;
}

/**
 * @brief Pravidlo 3, 4: Funkce zpracovává definice funkcí až po konec souboru
 * @param parser Ukazatel na strukturu parseru
 * @param list Ukazatel na seznam uzlů AST, kam se budou přidávat uzly funkcí
 */
void function_rest(Parser *parser, Nodelist *list) {
    switch (peek_at(parser, 0)->type) {
    case TOKEN_MAIN:
    case TOKEN_DEF:
        nodelist_add(list, function(parser));
        function_rest(parser, list);
        break;
    case TOKEN_EOF:

        break;
    default:
        syntax_error(parser, "unexpected token");
    }
}

/**
 * @brief Pravidlo 5: Funkce pro zpracování definice funkce.
 * @param parser Ukazatel na strukturu parseru.
 * @return Ukazatel na AST uzel reprezentující definici funkce(NODE_FUNCTION).
 */
ASTNode *function(Parser *parser) {
    ASTNode *node = create_ast_node(NODE_FUNCTION, peek_at(parser, 0)->line);
    node->function.isMain = main_opt(parser);
    expect(parser, TOKEN_DEF);
    node->function.name = strdup(expect(parser, TOKEN_IDENTIFIER)->tokenData.string);
    if (node->function.name == NULL) {
        error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
    }
    expect(parser, TOKEN_LPAREN);
    parameters(parser, node);
    expect(parser, TOKEN_RPAREN);
    node->function.returnType = return_type_opt(parser);
    expect(parser, TOKEN_ASSIGN);
    node->function.body = function_body(parser);
    return node;
}

/**
 * @brief Pravidlo 6, 7: Funkce pro zpracování volitelné anotace main.
 * @param parser Ukazatel na strukturu parseru.
 * @return Vrací true, pokud byla nalezena anotace main, jinak false.
 */
bool main_opt(Parser *parser) {
    switch (peek_at(parser, 0)->type) {
    case TOKEN_MAIN:
        main_neterm(parser); // jedna se o neterminal(main), ktery se vola
                             // main_neterm, protoze main je v C vstupni
                             // funkce programu
        return true;
    case TOKEN_DEF:
        return false;
    default:
        syntax_error(parser, "unexpected token");
        return false; // jen kvuli warningu, tato line by se nikdy nemela
                      // vykonat
    }
}

/**
 * @brief Pravidlo 8, 9: Funkce pro zpracování volitelného návratového typu
 * funkce.
 * @param parser Ukazatel na strukturu parseru.
 * @return Vrací datový typ návratové hodnoty funkce, pokud je specifikován,
 * jinak vrací DATA_UNKNOWN.
 */
DataType return_type_opt(Parser *parser) {
    switch (peek_at(parser, 0)->type) {
    case TOKEN_COLON:
        expect(parser, TOKEN_COLON);
        DataType datType = type(parser);
        return datType;
    case TOKEN_ASSIGN:
        return DATA_UNKNOWN;

    default:
        syntax_error(parser, "unexpected token");
        return DATA_UNKNOWN;
    }
}

/**
 * @brief Pravidlo 10: Funkce pro zpracování neterminálu main.
 * @param parser Ukazatel na strukturu parseru.
 */
void main_neterm(Parser *parser) {
    expect(parser, TOKEN_MAIN);
    newline_opt(parser);
}

/**
 * @brief Pravidlo 11, 12: Funkce pro zpracování volitelného nového řádku. Jde o
 * konec řádku mezi anotací main a definicí funkce(def).
 * @param parser Ukazatel na strukturu parseru.
 */
void newline_opt(Parser *parser) {
    switch (peek_at(parser, 0)->type) {
    case TOKEN_NEWLINE:
        expect(parser, TOKEN_NEWLINE);
        break;
    case TOKEN_DEF:
        break;

    default:
        syntax_error(parser, "unexpected token");
    }
}

/**
 * @brief Pravidlo 13, 14: Funkce pro zpracování seznamu parametrů funkce.
 * @param parser Ukazatel na strukturu parseru.
 * @param funcNode Uzel definice funkce NODE_FUNCTION do kterého se přidávají
 * parametry.
 */
void parameters(Parser *parser, ASTNode *funcNode) {
    switch (peek_at(parser, 0)->type) {
    case TOKEN_IDENTIFIER:
        parameter(parser, funcNode);
        parameter_rest(parser, funcNode);
        break;
    case TOKEN_RPAREN:
        break;

    default:
        syntax_error(parser, "unexpected token");
    }
}

/**
 * @brief Pravidlo 15, 16: Funkce pro zpracování zbytku seznamu parametrů.
 * @param parser Ukazatel na strukturu parseru.
 * @param funcNode Uzel definice funkce NODE_FUNCTION do kterého se přídávají
 * parametry.
 */
void parameter_rest(Parser *parser, ASTNode *funcNode) {
    switch (peek_at(parser, 0)->type) {
    case TOKEN_COMMA:
        expect(parser, TOKEN_COMMA);
        parameter_after_comma(parser, funcNode);
        break;
    case TOKEN_RPAREN:
        break;
    default:
        syntax_error(parser, "unexpected token");
    }
}

/**
 * @brief Pravidlo 17, 18: Funkce pro zpracování parametru po čárce.
 * @param parser Ukazatel na strukturu parseru.
 * @param funcNode Uzel definice funkce NODE_FUNCTION do kterého se přidávají
 * parametry.
 */
void parameter_after_comma(Parser *parser, ASTNode *funcNode) {
    switch (peek_at(parser, 0)->type) {
    case TOKEN_IDENTIFIER:
        parameter(parser, funcNode);
        parameter_rest(parser, funcNode);
        break;
    case TOKEN_RPAREN:
        // koncova carka je povolena jen pokud mezi ni a RPAREN je konec
        // radku
        if (newline_before_current(parser) == false) {
            syntax_error(parser, "trailing comma without newline");
        }
        break;
    default:
        syntax_error(parser, "unexpected token");
    }
}

/**
 * @brief Pravidlo 19: Funkce pro zpracování jednotlivého parametru (jméno :
 * typ). Parametr přidává na konec pole params v uzlu funkce funcNode a zvyšuje
 * paramCount.
 * @param parser Ukazatel na strukturu parseru.
 * @param funcNode Uzel definice funkce NODE_FUNCTION do kterého se přidávají
 * parametry.
 */
void parameter(Parser *parser, ASTNode *funcNode) {
    Token *idenName = expect(parser, TOKEN_IDENTIFIER);
    expect(parser, TOKEN_COLON);
    DataType datType = type(parser);
    Parameter *tmp =
        realloc(funcNode->function.params, (funcNode->function.paramCount + 1) * sizeof(Parameter));
    if (tmp == NULL) {
        error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
    }
    funcNode->function.params = tmp;
    funcNode->function.params[funcNode->function.paramCount].name =
        strdup(idenName->tokenData.string);
    if (funcNode->function.params[funcNode->function.paramCount].name == NULL) {
        error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
    }
    funcNode->function.params[funcNode->function.paramCount].type = datType;
    funcNode->function.paramCount++;
}

/**
 * @brief Pravidlo 20, 21, 22, 23, 55: Funkce pro zpracování typu dat.
 * @param parser Ukazatel na strukturu parseru.
 * @return Vrací datový typ odpovídající tokenu typu.
 */
DataType type(Parser *parser) {
    switch (peek_at(parser, 0)->type) {
    case TOKEN_INT:
        expect(parser, TOKEN_INT);
        return DATA_INT;
    case TOKEN_DOUBLE:
        expect(parser, TOKEN_DOUBLE);
        return DATA_DOUBLE;
    case TOKEN_STRING:
        expect(parser, TOKEN_STRING);
        return DATA_STRING;
    case TOKEN_UNIT:
        expect(parser, TOKEN_UNIT);
        return DATA_UNIT;
    case TOKEN_BOOLEAN:
        expect(parser, TOKEN_BOOLEAN);
        return DATA_BOOL;
    default:
        syntax_error(parser, "unexpected token");
        return DATA_UNKNOWN; // zase kvuli warningu, ale tato line by se
                             // nikdy nemela vykonat
    }
}

/**
 * @brief Pravidlo 24, 25: Funkce pro zpracování těla funkce.
 * @param parser Ukazatel na strukturu parseru.
 * @return Ukazatel na AST uzel reprezentující tělo funkce (NODE_BLOCK).
 */
ASTNode *function_body(Parser *parser) {
    if (peek_at(parser, 0)->type == TOKEN_NEWLINE) {
        return block(parser);
    } else if (expression_start(peek_at(parser, 0)->type) == true) {
        // jednoradkove telo balim do bloku s jednim vyrazem kvuli tomu aby
        // semantika a codegen dostaly telo pokazed ve stejnem tvaru
        ASTNode *node1 = create_ast_node(NODE_BLOCK, peek_at(parser, 0)->line);
        nodelist_init(&node1->block.statements);
        ASTNode *node2 = create_ast_node(NODE_EXPRESSION, peek_at(parser, 0)->line);
        node2->expressionStatement.expression = expression(parser);
        nodelist_add(&node1->block.statements, node2);
        expect(parser, TOKEN_NEWLINE);

        return node1;
    } else {
        syntax_error(parser, "unexpected token");
        return NULL;
    }
}

/**
 * @brief Funkce pro zjištění, zda-li daným tokenem může výraz začít. Používá se
 * pro rozhodování, zda se má volat precedenční analýza.
 * @param type Typ tokenu, který se má zkontrolovat.
 * @return Vrací true, pokud token může začínat výraz, jinak false.
 */
bool expression_start(enum TType type) {
    switch (type) {
    case TOKEN_IDENTIFIER:
    case TOKEN_INT_LITERAL:
    case TOKEN_DOUBLE_LITERAL:
    case TOKEN_STRING_LITERAL:
    case TOKEN_LPAREN:
    case TOKEN_MINUS:
    case TOKEN_PLUS:
    case TOKEN_TRUE:
    case TOKEN_FALSE:
    case TOKEN_NOT:
        return true;
    default:
        return false;
    }
}

/**
 * @brief Funkce pro zpracování výrazu. Volá precedenční analýzu.
 * @param parser Ukazatel na strukturu parseru.
 * @return Ukazatel na AST uzel reprezentující výraz.
 */
ASTNode *expression(Parser *parser) { return preceden_analyze(parser); }

/**
 * @brief Pravidlo 26: Funkce pro zpracování bloku příkazů. Je ohraničen INDENT
 * a DEDENT tokeny a musí obsahovat alespoň jeden příkaz.
 * @param parser Ukazatel na strukturu parseru.
 * @return Ukazatel na AST uzel reprezentující blok příkazů (NODE_BLOCK).
 */
ASTNode *block(Parser *parser) {
    ASTNode *node = create_ast_node(NODE_BLOCK, peek_at(parser, 0)->line);
    nodelist_init(&node->block.statements);
    expect(parser, TOKEN_NEWLINE);
    expect(parser, TOKEN_INDENT);
    block_statement(parser, &node->block.statements);
    block_statement_rest(parser, &node->block.statements);
    expect(parser, TOKEN_DEDENT);

    return node;
}

/**
 * @brief Pravidlo 27, 28: Funkce pro zpracování příkazů v bloku. Používá se zde
 * rekurze pro zpracování příkazů až do DEDENT viz funkce block.
 * @param parser Ukazatel na strukturu parseru.
 * @param list Ukazatel na seznam příkazů.
 */
void block_statement_rest(Parser *parser, Nodelist *list) {
    enum TType type = peek_at(parser, 0)->type;
    switch (peek_at(parser, 0)->type) {
    case TOKEN_DEDENT:
        break;

    default:
        if (expression_start(peek_at(parser, 0)->type) == true || type == TOKEN_VAR ||
            type == TOKEN_VAL || type == TOKEN_IF || type == TOKEN_WHILE || type == TOKEN_RETURN) {
            block_statement(parser, list);
            block_statement_rest(parser, list);
        } else {
            syntax_error(parser, "unexpected token");
        }
    }
}

/**
 * @brief Pravidlo 29, 30, 31: Funkce pro zpracování jednoho příkazu v bloku.
 * Jedná se o if, while nebo jednoduchý příkaz.
 * @param parser Ukazatel na strukturu parseru.
 * @param list Ukazatel na seznam příkazů.
 */
void block_statement(Parser *parser, Nodelist *list) {
    enum TType type = peek_at(parser, 0)->type;
    switch (peek_at(parser, 0)->type) {
    case TOKEN_IF: {
        ASTNode *node = if_statement(parser);
        nodelist_add(list, node);
        break;
    }
    case TOKEN_WHILE: {
        ASTNode *node = while_statement(parser);
        nodelist_add(list, node);
        break;
    }
    default:
        // Prikaz nesmi zacinat operatorem
        if (type == TOKEN_PLUS || type == TOKEN_MINUS || type == TOKEN_NOT) {
            syntax_error(parser, "line cannot start with unary operator");
        }

        if (expression_start(peek_at(parser, 0)->type) == true || type == TOKEN_VAR ||
            type == TOKEN_VAL || type == TOKEN_RETURN) {
            simple_line(parser, list);
        } else {
            syntax_error(parser, "unexpected token");
        }
    }
}

/**
 * @brief Pravidlo 32: Funkce pro zpracování celého řádku jednoduchých
 * příkazů(oddělených středníky). Jde o deklaraci, přiřazení, return nebo výraz.
 * @param parser Ukazatel na strukturu parseru.
 * @param list Ukazatel na seznam příkazů.
 */
void simple_line(Parser *parser, Nodelist *list) {
    ASTNode *node = simple_statement(parser);
    nodelist_add(list, node);
    simple_statement_rest(parser, list);
    expect(parser, TOKEN_NEWLINE);
}

/**
 * @brief Pravidlo 33, 34: Funkce pro zjištění co následuje po jednoduchém
 * příkazu. Pokud je to středník, tak se dál zpracuje v statement_opt.
 * @param parser Ukazatel na strukturu parseru.
 * @param list Ukazatel na seznam příkazů.
 */
void simple_statement_rest(Parser *parser, Nodelist *list) {
    switch (peek_at(parser, 0)->type) {
    case TOKEN_SEMICOL: {
        expect(parser, TOKEN_SEMICOL);
        statement_opt(parser, list);
        break;
    }
    case TOKEN_NEWLINE:
        break;
    default:
        syntax_error(parser, "unexpected token");
    }
}

/**
 * @brief Pravidlo 35: Funkce pro zpracování deklarace proměnné typu var nebo
 * val. Včetně jména, typu a inicializačního výrazu.
 * @param parser Ukazatel na strukturu parseru.
 * @return Ukazatel na AST uzel reprezentující deklaraci proměnné
 * (NODE_DECLARATION).
 */
ASTNode *declaration_var(Parser *parser) {
    ASTNode *node = create_ast_node(NODE_DECLARATION, peek_at(parser, 0)->line);
    // jak var tak val
    node->declaration.isVar = var_kind(parser);
    node->declaration.name = strdup(expect(parser, TOKEN_IDENTIFIER)->tokenData.string);
    if (node->declaration.name == NULL) {
        error_exit(ERR_INTERNAL, 0,
                   "Memory allocation failed"); // strdup vola malloc interne,
                                                // musime zkontrolovat
    }
    node->declaration.declaredType = type_opt(parser);
    expect(parser, TOKEN_ASSIGN);
    node->declaration.initExpression = expression(parser);

    return node;
}

/**
 * @brief Pravidlo 36, 37: Funkce pro zjištění, zda-li je deklarace proměnné
 * typu var nebo val. Používá se v declaration_var
 * @param parser Ukazatel na strukturu parseru.
 * @return Vrací true, pokud je deklarace typu var, jinak false.
 */
bool var_kind(Parser *parser) {
    switch (peek_at(parser, 0)->type) {
    case TOKEN_VAR:
        expect(parser, TOKEN_VAR);
        return true;
    case TOKEN_VAL:
        expect(parser, TOKEN_VAL);
        return false;
    default:
        syntax_error(parser, "unexpected token");
        return false; // zase kvuli warningu, ale tato line by se nikdy
                      // nemela vykonat
    }
}

/**
 * @brief Pravidlo 38, 39: Funkce pro zpracování volitelného typu proměnné.
 * Používá se v declaration_var.
 * @param parser Ukazatel na strukturu parseru.
 * @return Vrací datový typ proměnné, pokud je specifikován, jinak vrací
 * DATA_UNKNOWN.
 */
DataType type_opt(Parser *parser) {
    switch (peek_at(parser, 0)->type) {
    case TOKEN_COLON:
        expect(parser, TOKEN_COLON);
        return type(parser);
    case TOKEN_ASSIGN:
        return DATA_UNKNOWN;
        break;
    default:
        syntax_error(parser, "unexpected token");
        return DATA_UNKNOWN; // zase kvuli warningu, ale tato line by se
                             // nikdy nemela vykonat
    }
}

/**
 * @brief Pravidlo 40: Funkce pro zpracování příkazu return. Může obsahovat
 * volitelný výraz.
 * @param parser Ukazatel na strukturu parseru.
 * @return Ukazatel na AST uzel reprezentující příkaz return (NODE_RETURN).
 */
ASTNode *return_statement(Parser *parser) {
    ASTNode *node = create_ast_node(NODE_RETURN, peek_at(parser, 0)->line);
    expect(parser, TOKEN_RETURN);
    node->returnStatement.expression = expression_opt(parser);
    return node;
}

/**
 * @brief Pravidlo 41, 42: Funkce pro zpracování volitelného výrazu. Používá se
 * v return_statement.
 * @param parser Ukazatel na strukturu parseru.
 * @return Ukazatel na AST uzel reprezentující výraz, pokud je nalezen, jinak
 * NULL.
 */
ASTNode *expression_opt(Parser *parser) {
    switch (peek_at(parser, 0)->type) {
    case TOKEN_SEMICOL:
    case TOKEN_NEWLINE:
        return NULL;

    default:
        if (expression_start(peek_at(parser, 0)->type) == true) {
            return expression(parser);
        } else {
            syntax_error(parser, "unexpected token");
            return NULL;
        }
    }
}

/**
 * @brief Pravidlo 43: Funkce pro zpracování příkazu if. Může obsahovat
 * volitelný else blok.
 * @param parser Ukazatel na strukturu parseru.
 * @return Ukazatel na AST uzel reprezentující příkaz if (NODE_IF).
 */
ASTNode *if_statement(Parser *parser) {
    ASTNode *node = create_ast_node(NODE_IF, peek_at(parser, 0)->line);
    expect(parser, TOKEN_IF);
    node->ifStatement.condition = expression(parser);
    expect(parser, TOKEN_THEN);
    node->ifStatement.thenBlock = block(parser);
    node->ifStatement.elseBlock = else_opt(parser);
    return node;
}

/**
 * @brief Pravidlo 44: Funkce pro zpracování příkazu while.
 * @param parser Ukazatel na strukturu parseru.
 * @return Ukazatel na AST uzel reprezentující příkaz while (NODE_WHILE).
 */
ASTNode *while_statement(Parser *parser) {
    ASTNode *node = create_ast_node(NODE_WHILE, peek_at(parser, 0)->line);
    expect(parser, TOKEN_WHILE);
    node->whileStatement.condition = expression(parser);
    expect(parser, TOKEN_DO);
    node->whileStatement.body = block(parser);
    return node;
}

/**
 * @brief Pravidlo 45, 46, 47, 48: Funkce pro zpracování jednoduchého příkazu.
 * Může se jednat o deklaraci, přiřazení, return nebo výraz. Toto je taky jediné
 * místo kde gramatika není LL(1) (konflikt 46 a 48). Výraz musí zůstat celý pro
 * precedenční analýzu.
 * @param parser Ukazatel na strukturu parseru.
 * @return Ukazatel na AST uzel reprezentující jednoduchý příkaz.
 */
ASTNode *simple_statement(Parser *parser) {
    switch (peek_at(parser, 0)->type) {
    case TOKEN_VAR:
    case TOKEN_VAL:
        return declaration_var(parser);
    case TOKEN_IDENTIFIER:
        // koukam, tady o token dopredu abych vedel, jestli je to assignment
        // nebo expression statement
        if (peek_at(parser, 1)->type == TOKEN_ASSIGN) {
            return assignment(parser);
        } else {
            return expression_statement(parser);
        }
    case TOKEN_RETURN:
        return return_statement(parser);
    default:
        if (expression_start(peek_at(parser, 0)->type) == true) {
            return expression_statement(parser);
        } else {
            syntax_error(parser, "unexpected token");
            return NULL;
        }
    }
}

/**
 * @brief Pravidlo 49: Funkce pro zpracování přiřazení. Jde o jméno proměnné,
 * token přiřazení a výraz.
 * @param parser Ukazatel na strukturu parseru.
 * @return Ukazatel na AST uzel reprezentující přiřazení (NODE_ASSIGNMENT).
 */
ASTNode *assignment(Parser *parser) {
    ASTNode *node = create_ast_node(NODE_ASSIGNMENT, peek_at(parser, 0)->line);
    node->assignment.name = strdup(expect(parser, TOKEN_IDENTIFIER)->tokenData.string);
    if (node->assignment.name == NULL) {
        error_exit(ERR_INTERNAL, 0,
                   "Memory allocation failed"); // strdup vola malloc
    }
    expect(parser, TOKEN_ASSIGN);
    node->assignment.expression = expression(parser);
    return node;
}

/**
 * @brief Pravidlo 50: Funkce pro zpracování příkazu, který je pouze výrazem.
 * @param parser Ukazatel na strukturu parseru.
 * @return Ukazatel na AST uzel reprezentující příkaz, který je výrazem
 * (NODE_EXPRESSION).
 */
ASTNode *expression_statement(Parser *parser) {
    ASTNode *node = create_ast_node(NODE_EXPRESSION, peek_at(parser, 0)->line);
    node->expressionStatement.expression = expression(parser);
    return node;
}

/**
 * @brief Pravidlo 51, 52: Funkce pro zpracování volitelného else bloku. Používá
 * se v if_statement.
 * @param parser Ukazatel na strukturu parseru.
 * @return Ukazatel na AST uzel reprezentující else blok, pokud je nalezen,
 * jinak NULL.
 */
ASTNode *else_opt(Parser *parser) {
    Token *token = peek_at(parser, 0);
    switch (token->type) {
    case TOKEN_ELSE:
        expect(parser, TOKEN_ELSE);
        return else_block(parser);
    // tokeny niz jsou follow mnozina, if bez else, podle 52 vraci NULL
    case TOKEN_VAR:
    case TOKEN_VAL:
    case TOKEN_IDENTIFIER:
    case TOKEN_RETURN:
    case TOKEN_IF:
    case TOKEN_WHILE:
    case TOKEN_DEDENT:
        return NULL;
    default:
        if (expression_start(token->type) == true) {
            return NULL;
        }
        syntax_error(parser, "unexpected token");
        return NULL;
    }
}

/**
 * @brief Pravidlo 53, 54: Funkce pro zpracování else bloku. Může se jednat o
 * blok příkazů nebo o if příkaz (else if).
 * @param parser Ukazatel na strukturu parseru.
 * @return Ukazatel na AST uzel (NODE_BLOCK).
 */
ASTNode *else_block(Parser *parser) {
    Token *token = peek_at(parser, 0);

    switch (token->type) {
    case TOKEN_IF: {
        // else if balime do BLOCK, s jednim NODE_IF kvuli tomu aby
        // elseBlock byl vzdy blok a nebyl treba novy typ uzlu.
        ASTNode *node = create_ast_node(NODE_BLOCK, token->line);
        nodelist_init(&node->block.statements);
        nodelist_add(&node->block.statements, if_statement(parser));
        return node;
    }
    case TOKEN_NEWLINE:
        return block(parser);
    default:
        syntax_error(parser, "unexpected token");
        return NULL;
    }
}

/**
 * @brief Pravidlo 56, 57: Funkce pro zpracování zbytku řádku za středníkem. Buď
 * tedy další příkaz nebo nic. Používá se v simple_statement_rest.
 * @param parser Ukazatel na strukturu parseru.
 * @param list Ukazatel na seznam příkazů.
 */
void statement_opt(Parser *parser, Nodelist *list) {
    Token *token = peek_at(parser, 0);
    switch (token->type) {
    // pravidlo 57, strednik na konci radku
    case TOKEN_NEWLINE:
        break;
    case TOKEN_VAR:
    case TOKEN_VAL:
    case TOKEN_IDENTIFIER:
    case TOKEN_RETURN:
        nodelist_add(list, simple_statement(parser));
        simple_statement_rest(parser, list);
        break;
    default:
        if (expression_start(token->type) == true) {
            nodelist_add(list, simple_statement(parser));
            simple_statement_rest(parser, list);
        } else {
            syntax_error(parser, "unexpected token");
        }
    }
}

// Komentář v parser.h.
bool newline_before_current(Parser *parser) {
    Token *currentToken = peek_at(parser, 0);
    if (currentToken->line > parser->tokens->token[parser->currentIndex - 1].line) {
        return true;
    }
    return false;
}

// Komentář v parser.h.
ASTNode *parse(TokenArray *tokens) {
    Parser parser;
    parser.tokens = tokens;
    parser.currentIndex = 0;
    return program(&parser);
}
