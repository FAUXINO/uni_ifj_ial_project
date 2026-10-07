#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

typedef enum
{
	TOKEN_IDENTIFIER,
	TOKEN_INT,
	TOKEN_EOF
} tokenType;

typedef struct
{
	tokenType type;
	char *value;
} token;

typedef struct
{
	token *tokens;
	int count;
	int index;
} Parser;

token *peek(Parser *parser)
{
	if (parser->index >= parser->count)
	{
		return NULL;
	}
	else
	{
		return &parser->tokens[parser->index];
	}
}

int main()
{
	token myTokens[] = {
		{TOKEN_IDENTIFIER, "petula"}, {TOKEN_INT, "5"}, {TOKEN_EOF, NULL}};

	Parser parser;
	parser.tokens = myTokens;
	parser.count = 3;
	parser.index = 0;

	while (parser.tokens[parser.index].type != TOKEN_EOF)
	{
		token *lookahead = peek(&parser);

		printf("Token type: %d, value: %s\n", lookahead->type,
			   lookahead->value);

		parser.index++;
	}
	return 0;
}