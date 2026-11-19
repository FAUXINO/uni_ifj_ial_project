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

void InitTokenArray(TokenArray* tokenArray);

void AddToken(TokenArray* tokenArray, Token token);

Token GetToken(TokenArray* tokenArray, size_t n);

void FreeTokenArray(TokenArray* tokenArray);

void PrintTokenArray(TokenArray* tokenArray);

const char* TokenTypeToString(enum TType type);

#endif
