/**
* @file token_array.h
* @brief Hlavičkový soubor pro pole tokenů
* @author David Petrovský (xpetrod00)
* @date 19.11. 2026
*/

#ifndef TOKEN_ARRAY_H
#define TOKEN_ARRAY_H
#include <stddef.h>

#include "token.h"

typedef struct tokenArray {
	Token* token;

	size_t size;

	size_t capacity;

} TokenArray;

void init_token_array(TokenArray* tokenArray);

void add_token(TokenArray* tokenArray, Token token);

Token get_token(TokenArray* tokenArray, size_t n);

void free_token_array(TokenArray* tokenArray);

void print_token_array(TokenArray* tokenArray);

const char* token_type_to_string(enum TType type);

#endif
