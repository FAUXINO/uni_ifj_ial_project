#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "error.h"

int main()
{
    ASTNode *parent = create_ast_node(NODE_BINARY_OP, 1);
    parent->binaryOp.op = OP_ADD;

    ASTNode *child1 = create_ast_node(NODE_IDENTIFIER, 1);
    child1->identifier.name = strdup("promenna");

    parent->binaryOp.left = child1;

    ASTNode *child2 = create_ast_node(NODE_LITERAL, 1);
    child2->dataType = DATA_INT;
    child2->literal.value.intValue = 55;

    parent->binaryOp.right = child2;

    ASTNode *nodeBlock = create_ast_node(NODE_BLOCK, 1);
    nodelist_init(&nodeBlock->block.statements);
    for (int i = 0; i < 20; i++)
    {
        ASTNode *identifierNode = create_ast_node(NODE_IDENTIFIER, 1);
        identifierNode->identifier.name = strdup("promenna");
        nodelist_add(&nodeBlock->block.statements, identifierNode);
    }

    if(nodeBlock->block.statements.size != 20)
    {
        printf("spatna vel nodelistu\n");
        return 1;
    }

    node_free(parent);//uvolni i deti
    node_free(nodeBlock);
    printf("ok\n");
    return 0;

}