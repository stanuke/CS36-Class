#include "Tree.h"

int main()
{
    TreeNode *tree_t = NULL;
    puts("\nThe numbers added to the tree are:");

    srand(time(NULL));
    for (size_t i = 0; i <= 10; ++i)
    {
        int item = rand() % 100;
        printf("%4d", item);
        tree_t = insertNode(tree_t, item);
    }
    puts("\nPrint tree with in-order traversal.");
    printTree(tree_t);
    printf("\n");
}