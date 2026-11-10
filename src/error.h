#ifndef ERROR_H
#define ERROR_H


typedef enum {
	ERR_LEX = 1,
    ERR_SYNTAX = 2,
    ERR_SEMANTIC_UNDEFINED = 3,
    ERR_REDEFINITION = 4,
    ERR_CALL = 5,
    ERR_TYPE = 6,
    ERR_READONLY = 7,
    ERR_SEMANTIC_OTHER = 10,
    ERR_INTERNAL = 99
} ErrorCode;

void error_exit(ErrorCode code, int line, const char* message);

#endif