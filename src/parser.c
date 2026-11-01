#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include "token.h"
#include "token_array.h"

typedef struct
{
	TokenArray *tokens;
	size_t currentIndex;
} Parser;

Token *peek_at(Parser *parser, size_t offset);
void advance(Parser *parser);
void syntax_error(Parser *parser, char *message);
Token *expect(Parser *parser, enum TType expectedType);


void advance(Parser *parser)
{
	parser->currentIndex++;
}

void syntax_error(Parser *parser, char *message)
{
	fprintf(stderr, "token: %s %s\n", TokenTypeToString(peek_at(parser, 0)->type) , message);
	exit(2);
}

Token *expect(Parser *parser, enum TType expectedType)
{
    Token *lookahead = peek_at(parser, 0);

    if(lookahead->type == expectedType)
    {
        advance(parser);
        return lookahead;
    }
    
    syntax_error(parser, "unexpected token");
	return NULL;
}

Token *peek_at(Parser *parser, size_t offset)
{
	size_t index = parser->currentIndex + offset;

	if (index >= parser->tokens->size)
	{
		return &parser->tokens->token[parser->tokens->size-1];
	}
	else
	{
		return &parser->tokens->token[index];
	}
}


int main()
{
	Parser parser;
	TokenArray arr;
	InitTokenArray(&arr);
	parser.tokens = &arr;
	parser.currentIndex = 0;

	Token t;
	t.type = TOKEN_DEF;
	AddToken(&arr, t);

	t.type = TOKEN_LPAREN;
	AddToken(&arr,t);

	expect(&parser, TOKEN_DEF);
	expect(&parser, TOKEN_LPAREN);

	printf("ok\n");

	FreeTokenArray(&arr);
	return 0;
}