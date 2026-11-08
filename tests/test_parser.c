#include <stdio.h>
#include <string.h>
#include "parser.h"

int main()
{

	TokenArray arr;
	InitTokenArray(&arr);

	Token t;
	t.type = TOKEN_IMPORT;
	AddToken(&arr, t);

	t.type = TOKEN_IDENTIFIER;
	t.TokenData.string = strdup("ifj26");
	AddToken(&arr, t);

	t.type = TOKEN_DOT;
	AddToken(&arr, t);

	t.type = TOKEN_MUL;
	AddToken(&arr, t);

	t.type = TOKEN_NEWLINE;
	AddToken(&arr, t);

	t.type = TOKEN_DEF;
	AddToken(&arr, t);

	t.type = TOKEN_IDENTIFIER;
	t.TokenData.string = strdup("f");
	AddToken(&arr, t);

	t.type = TOKEN_LPAREN;
	AddToken(&arr, t);

	t.type = TOKEN_RPAREN;
	AddToken(&arr, t);

	t.type = TOKEN_ASSIGN;
	AddToken(&arr, t);

	t.type = TOKEN_INT_LITERAL;
	t.TokenData.int_lit = 1;
	AddToken(&arr, t);

	t.type = TOKEN_NEWLINE;
	AddToken(&arr, t);

	t.type = TOKEN_EOF;
	AddToken(&arr, t);

	parse(&arr);
	printf("ok\n");

	FreeTokenArray(&arr);
	return 0;
}