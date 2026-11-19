#ifndef TOKEN_H
#define TOKEN_H

// AI (Claude): Přepsání názvů tokenů z přiloženého Excel souboru
// Prompt: Do tohoto enum přepiš názvy tokenů z přiloženého excel souboru, názvy jsou ve sloupci Token
enum TType {
    // keywords
    TOKEN_DEF,
    TOKEN_DO,
    TOKEN_ELSE,
    TOKEN_IF,
    TOKEN_IMPORT,
    TOKEN_RETURN,
    TOKEN_THEN,
    TOKEN_VAL,
    TOKEN_VAR,
    TOKEN_WHILE,
    // keywords - typy
    TOKEN_INT,
    TOKEN_DOUBLE,
    TOKEN_STRING,
    TOKEN_UNIT,
    TOKEN_IDENTIFIER,
    // cisla
    TOKEN_INT_LITERAL,
    TOKEN_DOUBLE_LITERAL,
    TOKEN_STRING_LITERAL,
    // operatory
    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_MUL,
    TOKEN_DIV,
    TOKEN_LSSR,
    TOKEN_LSSREQL,
    TOKEN_MAIN,
    TOKEN_GRTR,
    TOKEN_GRTREQL,
    TOKEN_EQL,
    TOKEN_NEQL,
    // neoperatory
    TOKEN_ASSIGN,
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_COMMA,
    TOKEN_COLON,
    TOKEN_SEMICOL,
    TOKEN_DOT,
    // ostatni
    TOKEN_NEWLINE,
    TOKEN_INDENT,
    TOKEN_DEDENT,
    TOKEN_EOF,
    //boolthen
    TOKEN_BOOLEAN,
    TOKEN_TRUE,
    TOKEN_FALSE,
    TOKEN_NOT,
    TOKEN_AND,
    TOKEN_OR
};

typedef union data {
    int int_lit;
    double double_lit;
    char *string;
} Token_data;

typedef struct token {
    enum TType type;
    Token_data TokenData;
    int line;
    int column;
} Token;   

#endif // TOKEN_H