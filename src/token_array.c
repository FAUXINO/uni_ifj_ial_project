/**
 * @file token_array.c
 * @brief Implementace pole tokenů a jeho výpis.
 * @author David Petrovský (xpetrod00)
 * @date 19.11. 2026
 */

#include "token_array.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#define INITIAL_CAPACITY 64

void InitTokenArray(TokenArray* tokenArray) {
    tokenArray->token = malloc(INITIAL_CAPACITY * sizeof(Token));

    if (tokenArray->token == NULL) {
        fprintf(stderr, "Chyba při alokaci - token_array\n");
        exit(1);
    } else {
        tokenArray->capacity = INITIAL_CAPACITY;
        tokenArray->size = 0;
    }
}

void AddToken(TokenArray* tokenArray, Token token) {
    if (tokenArray->size == tokenArray->capacity) {
        Token* temp = realloc(tokenArray->token,
                              tokenArray->capacity * 2 * (sizeof(Token)));

        if (temp == NULL) {
            fprintf(stderr, "Chyba při realloc - token_array\n");
            exit(1);
        }

        tokenArray->token = temp;
        tokenArray->capacity = tokenArray->capacity * 2;
        temp = NULL;
    }

    tokenArray->token[tokenArray->size] = token;
    tokenArray->size++;
}

Token GetToken(TokenArray* tokenArray, size_t n) {
    Token token;

    if (n < tokenArray->size) {
        token = tokenArray->token[n];
    } else {
        fprintf(stderr, "Mimo rozsah pole tokenů\n");
        exit(1);
    }
    return token;
}

void FreeTokenArray(TokenArray* tokenArray) {
    for (size_t i = 0; i < tokenArray->size; i++) {
        if (tokenArray->token[i].type == TOKEN_IDENTIFIER ||
            tokenArray->token[i].type == TOKEN_STRING_LITERAL) {
            free(tokenArray->token[i].TokenData.string);
        }
    }

    free(tokenArray->token);
    tokenArray->token = NULL;
    tokenArray->size = 0;
    tokenArray->capacity = 0;
}

void PrintTokenArray(TokenArray* tokenArray) {
    for (size_t i = 0; i < tokenArray->size; i++) {
        switch (tokenArray->token[i].type) {
            case TOKEN_INT_LITERAL: {
                printf("[%d:%d] - %s - %d\n", tokenArray->token[i].line,
                       tokenArray->token[i].column,
                       TokenTypeToString(tokenArray->token[i].type),
                       tokenArray->token[i].TokenData.int_lit);
                break;
            }
            case TOKEN_DOUBLE_LITERAL: {
                printf("[%d:%d] - %s - %f\n", tokenArray->token[i].line,
                       tokenArray->token[i].column,
                       TokenTypeToString(tokenArray->token[i].type),
                       tokenArray->token[i].TokenData.double_lit);
                break;
            }
            case TOKEN_STRING_LITERAL: {
                printf("[%d:%d] - %s - %s\n", tokenArray->token[i].line,
                       tokenArray->token[i].column,
                       TokenTypeToString(tokenArray->token[i].type),
                       tokenArray->token[i].TokenData.string);
                break;
            }
            case TOKEN_IDENTIFIER: {
                printf("[%d:%d] - %s - %s\n", tokenArray->token[i].line,
                       tokenArray->token[i].column,
                       TokenTypeToString(tokenArray->token[i].type),
                       tokenArray->token[i].TokenData.string);
                break;
            }
            default: {
                printf("[%d:%d] - %s\n", tokenArray->token[i].line,
                       tokenArray->token[i].column,
                       TokenTypeToString(tokenArray->token[i].type));
                break;
            }
        }
    }
}

// AI (Claude): Úprava názvů Tokenů na text pro průběžný výpis pole tokenů.
// Prompt: Do této funkce vygeneruj switch, který na základě TType získaného z
// parametru funkce vrátí stejný TType, ale bez přípony TOKEN_
const char* TokenTypeToString(enum TType type) {
    switch (type) {
        case TOKEN_DEF:
            return "DEF";
        case TOKEN_DO:
            return "DO";
        case TOKEN_ELSE:
            return "ELSE";
        case TOKEN_IF:
            return "IF";
        case TOKEN_IMPORT:
            return "IMPORT";
        case TOKEN_RETURN:
            return "RETURN";
        case TOKEN_THEN:
            return "THEN";
        case TOKEN_VAL:
            return "VAL";
        case TOKEN_VAR:
            return "VAR";
        case TOKEN_WHILE:
            return "WHILE";
        case TOKEN_INT:
            return "INT";
        case TOKEN_DOUBLE:
            return "DOUBLE";
        case TOKEN_STRING:
            return "STRING";
        case TOKEN_UNIT:
            return "UNIT";
        case TOKEN_IDENTIFIER:
            return "IDENTIFIER";
        case TOKEN_INT_LITERAL:
            return "INT_LITERAL";
        case TOKEN_DOUBLE_LITERAL:
            return "DOUBLE_LITERAL";
        case TOKEN_STRING_LITERAL:
            return "STRING_LITERAL";
        case TOKEN_PLUS:
            return "PLUS";
        case TOKEN_MINUS:
            return "MINUS";
        case TOKEN_MUL:
            return "MUL";
        case TOKEN_DIV:
            return "DIV";
        case TOKEN_LSSR:
            return "LSSR";
        case TOKEN_LSSREQL:
            return "LSSREQL";
        case TOKEN_MAIN:
            return "MAIN";
        case TOKEN_GRTR:
            return "GRTR";
        case TOKEN_GRTREQL:
            return "GRTREQL";
        case TOKEN_EQL:
            return "EQL";
        case TOKEN_NEQL:
            return "NEQL";
        case TOKEN_ASSIGN:
            return "ASSIGN";
        case TOKEN_LPAREN:
            return "LPAREN";
        case TOKEN_RPAREN:
            return "RPAREN";
        case TOKEN_COMMA:
            return "COMMA";
        case TOKEN_COLON:
            return "COLON";
        case TOKEN_SEMICOL:
            return "SEMICOL";
        case TOKEN_DOT:
            return "DOT";
        case TOKEN_NEWLINE:
            return "NEWLINE";
        case TOKEN_INDENT:
            return "INDENT";
        case TOKEN_DEDENT:
            return "DEDENT";
        case TOKEN_EOF:
            return "EOF";
        default:
            return "UNKNOWN";
    }
}