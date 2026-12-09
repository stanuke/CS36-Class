#include <stdio.h>
#include <stdlib.h>

#define MAX_SIZE 20

typedef struct Node
{
    char data;
    struct Node *next;
} Node;

void printLinky(Node *arr);
void deleteNode(Node *arr, char val);

int main(void)
{
    Node *start = NULL;

    char val = 'a';
    Node *newNode = malloc(sizeof(Node));
    if (newNode == NULL) return 1;

    newNode->data = val;
    newNode->next = NULL;

    val = 'b';
    Node *bNode = malloc(sizeof(Node));
    if (bNode == NULL) return 1;
    bNode->data = val;
    bNode->next = NULL;

    val = 'v';
    Node *newStart = malloc(sizeof(Node));
    if (newStart == NULL) return 1;
    newStart->data = val;
    newStart->next = NULL;

    newNode->next = bNode;  // a -> b
    bNode->next = newStart; // b -> v
    start = newNode;

    char delVal = 'b';
    if (delVal == start->data)
    {
        Node *temp = start;
        start = start->next;
        free(temp);
        temp = NULL;
    }
    else
    {
        // Move both node items over to the next
        Node *prevPtr = start;
        Node *currPtr = start->next;

        while (currPtr != NULL && currPtr->data != delVal)
        {
            prevPtr = currPtr;
            currPtr = currPtr->next;
        }

        // Loop stopped: either found delVal, or hit the end (not found)
        if (currPtr != NULL)
        {
            Node *temp = currPtr;
            prevPtr->next = currPtr->next; // skip over the deleted node
            free(temp);
            temp = NULL;
        }
    }
    printLinky(start);
    return 0;
}

void printLinky(Node *arr)
{
    Node *current = arr;

    while (current != NULL)
    {
        printf("%c -> ", current->data);
        current = current->next;
    }
    printf("\n");
}