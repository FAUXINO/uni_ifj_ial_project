#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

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
bool expression_start(enum TType type);
bool expression_end(enum TType type);
void expression(Parser *parser);


void function_rest(Parser *parser);
void prolog(Parser *parser);
void program(Parser *parser);
void function(Parser *parser);
void main_opt(Parser *parser);
void return_type_opt(Parser *parser);
void main_neterm(Parser *parser);
void newline_opt(Parser *parser);
void parameters(Parser *parser);
void parameter_rest(Parser *parser);
void parameter_after_comma(Parser *parser);
void parameter(Parser *parser);
void type(Parser *parser);
void function_body(Parser *parser);
void block(Parser *parser);
void block_statement(Parser *parser);
void block_statement_rest(Parser *parser);
void simple_line(Parser *parser);
void simple_statement_rest(Parser *parser);
void declaration_var(Parser *parser);
void var_kind(Parser *parser);
void type_opt(Parser *parser);
void return_statement(Parser *parser);
void expression_opt(Parser *parser);
void if_statement(Parser *parser);
void while_statement(Parser *parser);
void simple_statement(Parser *parser);
void assignment(Parser *parser);
void expression_statement(Parser *parser);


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

//1. prolog
void prolog(Parser *parser)
{
	expect(parser, TOKEN_IMPORT);
	Token *iden = expect(parser, TOKEN_IDENTIFIER);
	if(strcmp(iden->TokenData.string, "ifj26") != 0)
	{
		syntax_error(parser, "bad import");
	}
	expect(parser, TOKEN_DOT);
	expect(parser, TOKEN_MUL);
}

//2. program
void program(Parser *parser)
{
	prolog(parser);
	expect(parser, TOKEN_NEWLINE);
	function_rest(parser);
	expect(parser, TOKEN_EOF);
}

//3, 4. function_rest
void function_rest(Parser *parser)
{
	switch(peek_at(parser, 0)->type)
	{
		case TOKEN_MAIN:
		case TOKEN_DEF:
			function(parser);
			function_rest(parser);
			break;
		case TOKEN_EOF:

			break;
		default:
			syntax_error(parser, "unexpected token");
	}
}

//5. function
void function(Parser *parser)
{
	main_opt(parser);
	expect(parser, TOKEN_DEF);
	expect(parser, TOKEN_IDENTIFIER);
	expect(parser, TOKEN_LPAREN);
	parameters(parser);
	expect(parser, TOKEN_RPAREN);
	return_type_opt(parser);
	expect(parser, TOKEN_ASSIGN);
	function_body(parser);
}

//6, 7. main_opt
void main_opt(Parser *parser)
{
	switch(peek_at(parser, 0)->type)
	{
		case TOKEN_MAIN:
			main_neterm(parser); //jedna se o neterminal(main), ktery se vola main_neterm, protoze main je klicove slovo
			break;
		case TOKEN_DEF:
			break;
		default:
			syntax_error(parser, "unexpected token");
	}
}

//8, 9. return_type_opt
void return_type_opt(Parser *parser)
{
	switch(peek_at(parser, 0)->type)
	{
		case TOKEN_COLON:
			expect(parser, TOKEN_COLON);
			type(parser);
			break;
		case TOKEN_ASSIGN:
			break;

		default:
			syntax_error(parser, "unexpected token");
	}
}

//10. main_neterm
void main_neterm(Parser *parser)
{
	expect(parser, TOKEN_MAIN);
	newline_opt(parser);
}

//11, 12. newline_opt
void newline_opt(Parser *parser)
{
	switch (peek_at(parser, 0)->type)
	{
		case TOKEN_NEWLINE:
			expect(parser, TOKEN_NEWLINE);
			break;
		case TOKEN_DEF:
			break;
		
		default:
			syntax_error(parser, "unexpected token");
	}
}

//13, 14. parameters
void parameters(Parser *parser)
{
	switch(peek_at(parser, 0)->type)
	{
		case TOKEN_IDENTIFIER:
			parameter(parser);
			parameter_rest(parser);
			break;
		case TOKEN_RPAREN:
			break;

		default:
			syntax_error(parser, "unexpected token");
	}
}

//15, 16. parameter_rest
void parameter_rest(Parser *parser)
{
	switch(peek_at(parser, 0)->type)
	{
		case TOKEN_COMMA:
			expect(parser, TOKEN_COMMA);
			parameter_after_comma(parser);
			break;
		case TOKEN_RPAREN:
			break;
		default:
			syntax_error(parser, "unexpected token");
		
	}
}

//17, 18. parameter_after_comma
void parameter_after_comma(Parser *parser)
{
	switch(peek_at(parser, 0)->type)
	{
		case TOKEN_IDENTIFIER:
			parameter(parser);
			parameter_rest(parser);
			break;
		case TOKEN_RPAREN:
			break;
		default:
			syntax_error(parser, "unexpected token");
	}
}

//19. parameter
void parameter(Parser *parser)
{
	expect(parser, TOKEN_IDENTIFIER);
	expect(parser, TOKEN_COLON);
	type(parser);
}

//20, 21, 22, 23. type
void type(Parser *parser)
{
	switch(peek_at(parser, 0)->type)
	{
		case TOKEN_INT:
			expect(parser, TOKEN_INT);
			break;
		case TOKEN_DOUBLE:
			expect(parser, TOKEN_DOUBLE);
			break;
		case TOKEN_STRING:
			expect(parser, TOKEN_STRING);
			break;
		case TOKEN_UNIT:
			expect(parser, TOKEN_UNIT);
			break;
		default:
			syntax_error(parser, "unexpected token");
	}
}

//24, 25. function_body
void function_body(Parser *parser)
{
	if(peek_at(parser, 0)->type == TOKEN_NEWLINE)
	{
		block(parser);
	}
	else if(expression_start(peek_at(parser, 0)->type) == true)
	{
		expression(parser);
		expect(parser, TOKEN_NEWLINE);
	}
	else
	{
		syntax_error(parser, "unexpected token");
	}
		
}

bool expression_start(enum TType type)
{
	switch(type)
	{
		case TOKEN_IDENTIFIER:
		case TOKEN_INT_LITERAL:
		case TOKEN_DOUBLE_LITERAL:
		case TOKEN_STRING_LITERAL:
		case TOKEN_LPAREN:
		case TOKEN_MINUS:
		case TOKEN_PLUS:
			return true;
		default:
			return false;
	}
}

bool expression_end(enum TType type)
{
	switch(type)
	{
		case TOKEN_NEWLINE:
		case TOKEN_SEMICOL:
		case TOKEN_THEN:
		case TOKEN_DO:
		case TOKEN_EOF:
			return true;
		default:
			return false;
	}
}

//TEMPORARY kvuli precedencni analyze, ktera jeste neni implementovana
void expression(Parser *parser)
{
	while(expression_end(peek_at(parser, 0)->type) == false)
	{
		advance(parser);
	}
}

//26. block
void block(Parser *parser)
{
	expect(parser, TOKEN_NEWLINE);
	expect(parser, TOKEN_INDENT);
	block_statement(parser);
	block_statement_rest(parser);
	expect(parser, TOKEN_DEDENT);
}

//27, 28. block_statement_rest
void block_statement_rest(Parser *parser)
{
	enum TType type = peek_at(parser, 0)->type;
	switch(peek_at(parser, 0)->type)
	{
		case TOKEN_DEDENT:
			break;

		default:
			if(expression_start(peek_at(parser,0)->type) == true ||
				type == TOKEN_VAR || type == TOKEN_VAL || type == TOKEN_IF || type == TOKEN_WHILE ||
				type == TOKEN_RETURN)
				{
					block_statement(parser);
					block_statement_rest(parser);
				}
				else
				{
					syntax_error(parser, "unexpected token");
				}
	}
}


//29, 30, 31. block_statement
void block_statement(Parser *parser)
{
	enum TType type = peek_at(parser, 0)->type;
	switch(peek_at(parser, 0)->type)
	{
		case TOKEN_IF:
			if_statement(parser);
			break;
		case TOKEN_WHILE:
			while_statement(parser);
			break;

		default:
			if(expression_start(peek_at(parser,0)->type) == true ||
				type == TOKEN_VAR || type == TOKEN_VAL || type == TOKEN_RETURN)
				{
					simple_line(parser);
				}
				else
				{
					syntax_error(parser, "unexpected token");
				}
	}
}

//32. simple_line
void simple_line(Parser *parser)
{
	simple_statement(parser);
	simple_statement_rest(parser);
	expect(parser, TOKEN_NEWLINE);
}

//33, 34. simple_statement_rest
void simple_statement_rest(Parser *parser)
{
	switch(peek_at(parser, 0)->type)
	{
		case TOKEN_SEMICOL:
			expect(parser, TOKEN_SEMICOL);
			simple_statement(parser);
			simple_statement_rest(parser);
			break;
		case TOKEN_NEWLINE:
			break;
		default:
			syntax_error(parser, "unexpected token");
	}
}

//35. declaration_var
void declaration_var(Parser *parser)
{
	var_kind(parser);
	expect(parser, TOKEN_IDENTIFIER);
	type_opt(parser);
	expect(parser, TOKEN_ASSIGN);
	expression(parser);
}

//36,37. var_kind
void var_kind(Parser *parser)
{
	switch(peek_at(parser, 0)->type)
	{
		case TOKEN_VAR:
			expect(parser, TOKEN_VAR);
			break;
		case TOKEN_VAL:
			expect(parser, TOKEN_VAL);
			break;
		default:
			syntax_error(parser, "unexpected token");
	}
}

//38, 39. type_opt
void type_opt(Parser *parser)
{
	switch(peek_at(parser, 0)->type)
	{
		case TOKEN_COLON:
			expect(parser, TOKEN_COLON);
			type(parser);
			break;
		case TOKEN_ASSIGN:
			break;
		default:
			syntax_error(parser, "unexpected token");
	}
}

//40. return_statement
void return_statement(Parser *parser)
{
	expect(parser, TOKEN_RETURN);
	expression_opt(parser);
}

//41, 42. expression_opt
void expression_opt(Parser *parser)
{
	switch(peek_at(parser, 0)->type)
	{
		case TOKEN_SEMICOL:
		case TOKEN_NEWLINE:
			break;
	
		default:
			if(expression_start(peek_at(parser,0)->type) == true)
				{
					expression(parser);
				}
				else
				{
					syntax_error(parser, "unexpected token");
				}
	}
}

//43. if_statement
void if_statement(Parser *parser)
{
	expect(parser, TOKEN_IF);
	expression(parser);
	expect(parser, TOKEN_THEN);
	block(parser);
	expect(parser, TOKEN_ELSE);
	block(parser);
}

//44. while_statement
void while_statement(Parser *parser)
{
	expect(parser, TOKEN_WHILE);
	expression(parser);
	expect(parser, TOKEN_DO);
	block(parser);
}

//45, 46, 47, 48. simple_statement
void simple_statement(Parser *parser)
{
	switch(peek_at(parser, 0)->type)
	{
		case TOKEN_VAR:
		case TOKEN_VAL:
			declaration_var(parser);
			break;
		case TOKEN_IDENTIFIER:
			if(peek_at(parser, 1)->type == TOKEN_ASSIGN)
			{
				assignment(parser);
			}
			else
			{
				expression_statement(parser);
			}
			break;
		case TOKEN_RETURN:
			return_statement(parser);
			break;
		default:
			if(expression_start(peek_at(parser,0)->type) == true)
			{
				expression_statement(parser);
			}
			else
			{
				syntax_error(parser, "unexpected token");
			}
	}
}

//49. assignment
void assignment(Parser *parser)
{
	expect(parser, TOKEN_IDENTIFIER);
	expect(parser, TOKEN_ASSIGN);
	expression(parser);
}

//50. expression_statement
void expression_statement(Parser *parser)
{
	expression(parser);
}

void parse(TokenArray *tokens)
{
	Parser parser;
	parser.tokens = tokens;
	parser.currentIndex = 0;
	program(&parser);
}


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