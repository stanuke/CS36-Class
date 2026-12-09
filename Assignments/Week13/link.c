#include <stdio.h>
#include <stdlib.h>

// singly linked list node holding one char
typedef struct Node
{
    char data;
    struct Node *next;
} Node;

// Prototypes
Node *insertNode(Node *startPtr, char value);
Node *deleteNode(Node *startPtr, char value);
void printList(Node *startPtr);
void recursivePrint(Node *startPtr);
void rfree(Node *list);


int main(void)
{
    Node *startPtr = NULL;

    startPtr = insertNode(startPtr, 'e');
    startPtr = insertNode(startPtr, 'd');
    startPtr = insertNode(startPtr, 'c');
    startPtr = insertNode(startPtr, 'b');
    startPtr = insertNode(startPtr, 'a');

    printList(startPtr);

    startPtr = deleteNode(startPtr, 'd');

    recursivePrint(startPtr);
    printf("\n");

    rfree(startPtr);
    startPtr = NULL;

    return 0;
}

// inserts value at the front of the list, returns the new start of the list
Node *insertNode(Node *head, char value)
{
    Node *newHead = malloc(sizeof(Node));
    if (newHead == NULL)
    {
        puts("Memory allocation failed.");
        return head;
    }

    newHead->data = value;
    newHead->next = head;

    return newHead;
}

// removes the first node matching value, returns the start of the list
Node *deleteNode(Node *startPtr, char value)
{
    if (startPtr == NULL)
    {
        puts("Linked List Is Empty");
        return NULL;
    }

    if (startPtr->data == value)
    {
        Node *temp = startPtr;
        startPtr = startPtr->next;
        free(temp);
        return startPtr;
    }

    Node *previous = startPtr;
    Node *current = startPtr->next;

    while (current != NULL && current->data != value)
    {
        previous = current;
        current = current->next;
    }

    if (current == NULL)
    {
        printf("'%c' not found in list\n", value);
        return startPtr;
    }

    previous->next = current->next;
    free(current);

    return startPtr;
}

// prints the list as: startPtr -> a -> b -> c
void printList(Node *startPtr)
{
    printf("startPtr");
    while (startPtr != NULL)
    {
        printf(" -> %c", startPtr->data);
        startPtr = startPtr->next;
    }
    printf("\n");
}

// prints the list in reverse order using recursion
void recursivePrint(Node *head)
{
    if (head == NULL)
    {
        return;
    }

    recursivePrint(head->next);
    printf("%c -> ", head->data);
}

// recursively frees every node, frees the rest of the list before the current node
void rfree(Node *head)
{
    if (head == NULL)
    {
        return;
    }

    rfree(head->next);
    free(head);
}