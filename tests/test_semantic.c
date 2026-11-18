// Projekt: Implementace prekladace imperativniho jazyka IFJ26
// Soubor:  test_semantic.c
// Vygenerovano AI (Claude). Prompt: "Napis mi test na semantickou analyzu,
// at zkontroluje, ze spravne hlasi chyby a ze spravny program projde."
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "ast.h"
#include "error.h"
#include "semantic.h"
#include "symtable.h"

static ASTNode *lit(DataType type)
{
    ASTNode *n = create_ast_node(NODE_LITERAL, 1);
    n->dataType = type;
    if (type == DATA_STRING)
        n->literal.value.stringValue = strdup("a");
    return n;
}

static ASTNode *bin(OperatorType op, ASTNode *l, ASTNode *r)
{
    ASTNode *n = create_ast_node(NODE_BINARY_OP, 1);
    n->binaryOp.op = op;
    n->binaryOp.left = l;
    n->binaryOp.right = r;
    return n;
}

// program s jednou funkci main (Unit), jejiz telo je jeden prikaz
static ASTNode *main_with(ASTNode *stmt)
{
    ASTNode *body = create_ast_node(NODE_BLOCK, 1);
    nodelist_init(&body->block.statements);
    if (stmt)
        nodelist_add(&body->block.statements, stmt);
    ASTNode *fn = create_ast_node(NODE_FUNCTION, 1);
    fn->function.name = strdup("main");
    fn->function.isMain = 1;
    fn->function.returnType = DATA_UNIT;
    fn->function.body = body;
    ASTNode *prog = create_ast_node(NODE_PROGRAM, 1);
    nodelist_init(&prog->program.functions);
    nodelist_add(&prog->program.functions, fn);
    return prog;
}

// val x = <init>
static ASTNode *decl(ASTNode *init)
{
    ASTNode *n = create_ast_node(NODE_DECLARATION, 1);
    n->declaration.name = strdup("x");
    n->declaration.declaredType = DATA_UNKNOWN;
    n->declaration.initExpression = init;
    return n;
}

// if (cond) { } bez else
static ASTNode *short_if(ASTNode *cond)
{
    ASTNode *n = create_ast_node(NODE_IF, 1);
    n->ifStatement.condition = cond;
    n->ifStatement.thenBlock = create_ast_node(NODE_BLOCK, 1);
    nodelist_init(&n->ifStatement.thenBlock->block.statements);
    n->ifStatement.elseBlock = NULL;
    return n;
}

// chyba v analyze konci exit(), proto bezi v potomkovi
static int run(ASTNode *tree)
{
    pid_t pid = fork();
    if (pid == 0) {
        freopen("/dev/null", "w", stderr);
        SymTable st;
        st_init(&st);
        semantic_analyze(tree, &st);
        exit(0);
    }
    int status = 0;
    waitpid(pid, &status, 0);
    node_free(tree);
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

static int check(const char *name, ASTNode *tree, int expected)
{
    int got = run(tree);
    if (got != expected) {
        printf("%s: vyslo %d, ocekavano %d\n", name, got, expected);
        return 1;
    }
    return 0;
}

int main()
{
    int bad = 0;
    bad += check("prazdny main", main_with(NULL), 0);
    bad += check("val x = 1 + \"a\"",
                 main_with(decl(bin(OP_ADD, lit(DATA_INT), lit(DATA_STRING)))),
                 ERR_TYPE);
    bad += check("if bez else",
                 main_with(short_if(bin(OP_LSSR, lit(DATA_INT), lit(DATA_INT)))), 0);
    bad += check("if (1) bez else", main_with(short_if(lit(DATA_INT))), ERR_TYPE);
    bad += check("true && false",
                 main_with(decl(bin(OP_AND, lit(DATA_BOOL), lit(DATA_BOOL)))), 0);
    bad += check("1 && true",
                 main_with(decl(bin(OP_AND, lit(DATA_INT), lit(DATA_BOOL)))),
                 ERR_TYPE);
    if (bad) {
        return 1;
    }
    printf("ok\n");
    return 0;
}
