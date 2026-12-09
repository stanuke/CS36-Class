#include <stdio.h>
#include <stdlib.h>

typedef struct Node
{
    char data;
    struct Node *next;
} Node;

typedef struct
{
    int count;
    Node *head;
    Node *tail;
} Queue;

void enqueue(Queue *q, char val);
void dequeue(Queue *);
void printQueue(Queue *);

int main(void)
{
    Queue queue1;
    queue1.count = 0;
    queue1.head = NULL;
    queue1.tail = NULL;

    // Add to Queue
    enqueue(&queue1, 'w');
    enqueue(&queue1, 'x');
    enqueue(&queue1, 'y');
    enqueue(&queue1, 'z');

    // Display Queue
    printQueue(&queue1);

    // Delete items from Queue
    dequeue(&queue1);
    dequeue(&queue1);
}

void enqueue(Queue *qInsert, char insertVal)
{
    Node *addNode = malloc(sizeof(Node));
    // If malloc is NULL then output Error
    // otherwise if malloc isn't NULL then we know it has something
    if (!addNode)
    {
        puts("Error");
    }
    else
    {
        addNode->data = insertVal;
        addNode->next = NULL;

        if (qInsert->head == NULL) // when queue list only consists of one node
        {
            qInsert->head = addNode;
            qInsert->tail = addNode;
            qInsert->count++;
        }
        else // where queue list is more than one item
        {
            // Need to adjust the queueus next value
            qInsert->tail->next = addNode;
            qInsert->tail = addNode;
            qInsert->count++;
        }
    }
    addNode = NULL;
}

void dequeue(Queue *qlist)
{
    if (qlist->head != NULL)
    {
        Node *delNode = qlist->head;
        qlist->head = delNode->next;
        qlist->count--;

        delNode->data = ' ';
        free(delNode);
        delNode = NULL;
    }
    else
    {
        puts("Queue is empty");
    }
}

void printQueue(Queue *qlist)
{
    Node *cursor = qlist->head;
    printf("Queue with %d elements ->", qlist->count);
    while (cursor != NULL)
    {
        printf("%c->", cursor->data);
        cursor = cursor->next;
    }
    puts("NULL");
}