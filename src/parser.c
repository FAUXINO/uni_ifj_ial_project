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
	int currentIndex;
} Parser;

token *peek(Parser *parser)
{
	if (parser->currentIndex >= parser->count)
	{
		return NULL;
	}
	else
	{
		return &parser->tokens[parser->currentIndex];
	}
}

token *expect(Parser *parser, tokenType expectedType)
{
    token *lookahead = peek(parser);

    if (lookahead == NULL)
    {
        printf("segmentation fault");
        exit(1);
    }
    
    
    if(lookahead->type == expectedType)
    {
        parser->currentIndex++;
        return lookahead;
    }
    
    printf("syntax error");
    exit(1);

}


int main()
{
	token myTokens[] = {
		{TOKEN_IDENTIFIER, "petula"}, {TOKEN_INT, "5"}, {TOKEN_EOF, NULL}};

	Parser parser;
	parser.tokens = myTokens;
	parser.count = 3;
	parser.currentIndex = 0;

	token *token1 = expect(&parser, TOKEN_IDENTIFIER);
    printf("Token 1: Type: %d, Value: %s\n", token1->type, token1->value);

    token *token2 = expect(&parser, TOKEN_INT);
    printf("Token 2: Type: %d, Value: %s\n", token2->type, token2->value);

    token *token3 = expect(&parser, TOKEN_EOF);
    printf("Token 3: Type: %d, Value: %s\n", token3->type, token3->value ? token3->value : "NULL");

	return 0;
}