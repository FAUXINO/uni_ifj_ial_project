#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "parser.h"

void add(TokenArray *arr, enum TType type)
{
    Token t;
    t.type = type;
    AddToken(arr, t);
}

void add_id(TokenArray *arr, const char *id)
{
    Token t;
    t.type = TOKEN_IDENTIFIER;
    t.TokenData.string = strdup(id);
    AddToken(arr, t);
}


enum TType word_to_type(char *word)
{
    if (strcmp(word, "+") == 0)
    {
        return TOKEN_PLUS;
    }
    else if (strcmp(word, "-") == 0)
    {
        return TOKEN_MINUS;
    }
    else if (strcmp(word, "*") == 0)
    {
        return TOKEN_MUL;
    }
    else if (strcmp(word, "/") == 0)
    {
        return TOKEN_DIV;
    }
    else if (strcmp(word, "<") == 0)
    {
        return TOKEN_LSSR;
    }
    else if (strcmp(word, "<=") == 0)
    {
        return TOKEN_LSSREQL;
    }
    else if (strcmp(word, ">") == 0)
    {
        return TOKEN_GRTR;
    }
    else if (strcmp(word, ">=") == 0)
    {
        return TOKEN_GRTREQL;
    }
    else if (strcmp(word, "==") == 0)
    {
        return TOKEN_EQL;
    }
    else if (strcmp(word, "!=") == 0)
    {
        return TOKEN_NEQL;
    }
    else if (strcmp(word, "(") == 0)
    {
        return TOKEN_LPAREN;
    }
    else if (strcmp(word, ")") == 0)
    {
        return TOKEN_RPAREN;
    }
    else if (strcmp(word, ",") == 0)
    {
        return TOKEN_COMMA;
    }
    else if(isdigit(word[0]))
    {
        return TOKEN_INT_LITERAL;
    }
    else
    {
        return TOKEN_IDENTIFIER;
    }
}

int main(int argc, char *argv[])
{
    TokenArray tokenArray;
    InitTokenArray(&tokenArray);
    for (int i = 1; i < argc; i++)
    {
        if(word_to_type(argv[i]) == TOKEN_IDENTIFIER)
        {
            add_id(&tokenArray, argv[i]);
        }
        else
        {
            add(&tokenArray, word_to_type(argv[i]));
        }       
    }
    add(&tokenArray, TOKEN_EOF);

    Parser parser;
    parser.tokens = &tokenArray;
    parser.currentIndex = 0;
    ASTNode *tree = preceden_analyze(&parser);

    if(peek_at(&parser, 0)->type == TOKEN_EOF)
    {
        printf("ok\n");
        node_free(tree);
        return 0;
    }
    else
    {
        printf("big bad\n");
        return 1;
    }
}
