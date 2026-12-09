// unable to use . for header files can only use _

#ifndef TREE_H
#define TREE_H

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

typedef struct Node
{
    int *data;
    struct Node *next;
} Node;

typedef struct TreeNode
{
    int data;
    struct TreeNode *left;
    struct TreeNode *right;
} TreeNode;

TreeNode *insertNode(TreeNode *root, int value);
void printTree(TreeNode *root);

TreeNode *insertNode(TreeNode *root, int value)
{
    if (root == NULL)
    {
        TreeNode *newNode = malloc(sizeof(TreeNode));
        if (newNode == NULL)
        {
            puts("newNode failed to allocate memory.");
        }
        else
        {
            newNode->data = value;
            newNode->left = NULL;
            newNode->right = NULL;
            return newNode;
        }
    }
    else
    {
        // left aligned avl
        if (value < root->data)
        {
            root->left = insertNode(root->left, value);
        }
        else if (value > root->data)
        {
            root->right = insertNode(root->right, value);
        }
        else
        {
            puts("Duplicate value exists already");
        }
    }
    return root;
}

void printTree(TreeNode *root)
{
    if (root == NULL)
    {
        return;
    }
    printTree(root->left);
    printf("%4d", root->data);
    printTree(root->right);
}
#endif