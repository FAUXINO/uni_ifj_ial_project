#include "token.h"
#include <stddef.h>

typedef struct tokenArray {
    Token *token;
    size_t size;
    size_t capacity;
} TokenArray;

void InitTokenArray(TokenArray *tokenArray);
void AddToken(TokenArray *tokenArray, Token token);
Token GetToken(TokenArray *tokenArray, size_t n);
void FreeTokenArray(TokenArray* tokenArray);
void PrintTokenArray(TokenArray* tokenArray);
const char* TokenTypeToString(enum TType type);