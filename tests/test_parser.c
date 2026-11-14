#include <stdio.h>
#include <string.h>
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

int main()
{

	TokenArray arr;
	InitTokenArray(&arr);

	add(&arr, TOKEN_IMPORT);
    add_id(&arr, "ifj26");
    add(&arr, TOKEN_DOT);
    add(&arr, TOKEN_MUL);
    add(&arr, TOKEN_NEWLINE);
    add(&arr, TOKEN_DEF);
    add_id(&arr, "factorial");
    add(&arr, TOKEN_LPAREN);
    add_id(&arr, "n");
    add(&arr, TOKEN_COLON);
    add(&arr, TOKEN_INT);
    add(&arr, TOKEN_RPAREN);
    add(&arr, TOKEN_COLON);
    add(&arr, TOKEN_INT);
    add(&arr, TOKEN_ASSIGN);
    add(&arr, TOKEN_NEWLINE);
    add(&arr, TOKEN_INDENT);
    add(&arr, TOKEN_VAR);
    add_id(&arr, "result");
    add(&arr, TOKEN_ASSIGN);
    add(&arr, TOKEN_INT_LITERAL);
    add(&arr, TOKEN_NEWLINE);
    add(&arr, TOKEN_VAR);
    add_id(&arr, "i");
    add(&arr, TOKEN_COLON);
    add(&arr, TOKEN_INT);
    add(&arr, TOKEN_ASSIGN);
    add_id(&arr, "n");
    add(&arr, TOKEN_NEWLINE);
    add(&arr, TOKEN_WHILE);
    add_id(&arr, "i");
    add(&arr, TOKEN_GRTR);
    add(&arr, TOKEN_INT_LITERAL);
    add(&arr, TOKEN_DO);
    add(&arr, TOKEN_NEWLINE);
    add(&arr, TOKEN_INDENT);
    add_id(&arr, "result");
    add(&arr, TOKEN_ASSIGN);
    add_id(&arr, "result");
    add(&arr, TOKEN_MUL);
    add_id(&arr, "i");
    add(&arr, TOKEN_NEWLINE);
    add_id(&arr, "i");
    add(&arr, TOKEN_ASSIGN);
    add_id(&arr, "i");
    add(&arr, TOKEN_MINUS);
    add(&arr, TOKEN_INT_LITERAL);
    add(&arr, TOKEN_NEWLINE);
    add(&arr, TOKEN_DEDENT);
    add_id(&arr, "result");
    add(&arr, TOKEN_NEWLINE);
    add(&arr, TOKEN_DEDENT);
    add(&arr, TOKEN_MAIN);
    add(&arr, TOKEN_DEF);
    add_id(&arr, "runFoo");
    add(&arr, TOKEN_LPAREN);
    add(&arr, TOKEN_RPAREN);
    add(&arr, TOKEN_COLON);
    add(&arr, TOKEN_UNIT);
    add(&arr, TOKEN_ASSIGN);
    add(&arr, TOKEN_NEWLINE);
    add(&arr, TOKEN_INDENT);
    add(&arr, TOKEN_VAL);
    add_id(&arr, "n");
    add(&arr, TOKEN_ASSIGN);
    add_id(&arr, "readInt");
    add(&arr, TOKEN_LPAREN);
    add(&arr, TOKEN_RPAREN);
    add(&arr, TOKEN_NEWLINE);
    add(&arr, TOKEN_VAL);
    add_id(&arr, "result");
    add(&arr, TOKEN_ASSIGN);
    add_id(&arr, "factorial");
    add(&arr, TOKEN_LPAREN);
    add_id(&arr, "n");
    add(&arr, TOKEN_RPAREN);
    add(&arr, TOKEN_NEWLINE);
    add_id(&arr, "print");
    add(&arr, TOKEN_LPAREN);
    add_id(&arr, "result");
    add(&arr, TOKEN_RPAREN);
    add(&arr, TOKEN_NEWLINE);
    add_id(&arr, "print");
    add(&arr, TOKEN_LPAREN);
    Token token;
    token.type = TOKEN_STRING_LITERAL;
    token.TokenData.string = strdup("\\n");
    AddToken(&arr, token);
    add(&arr, TOKEN_RPAREN);
    add(&arr, TOKEN_NEWLINE);
    add(&arr, TOKEN_DEDENT);
    add(&arr, TOKEN_EOF);   



	ASTNode *tree = parse(&arr);
    node_free(tree);
	printf("ok\n");

	FreeTokenArray(&arr);
	return 0;
}