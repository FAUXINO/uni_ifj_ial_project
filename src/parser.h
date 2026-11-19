/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autor: Petr Novák (xnovakp02)
 */

#ifndef PARSER_H
#define PARSER_H
#include <stdbool.h>

#include "ast.h"
#include "token_array.h"

typedef struct {
	TokenArray *tokens;
	size_t currentIndex;
} Parser;

ASTNode *parse(TokenArray *tokens);
Token *peek_at(Parser *parser, size_t offset);
void advance(Parser *parser);
void syntax_error(Parser *parser, char *message);
Token *expect(Parser *parser, enum TType expectedType);
bool expression_end(enum TType type);
ASTNode *preceden_analyze(Parser *parser);
bool newline_before_current(Parser *parser);

#endif	// PARSER_H