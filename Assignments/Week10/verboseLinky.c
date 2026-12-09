// CS 36 - C Programming
// Lab14a - Linked List Code-Along

#include <stdio.h>
#include <stdlib.h>

typedef struct ListNode
{
   char data;
   struct ListNode *nextPtr;
} ListNode;

static size_t list_length = 0;

int main()
{

   // Create pointer to our Linked List
   char value = 'a';
   ListNode *startNode = malloc(sizeof(ListNode));
   if (startNode == NULL) return 1;
   startNode->data = value;
   startNode->nextPtr = NULL;
   printf("\n startNode -> %c\n", startNode->data);

   // Insert node into existing list ('b')
   ListNode *bNode = malloc(sizeof(ListNode));
   value = 'b';
   if (bNode == NULL) return 1;
   bNode->data = value;
   bNode->nextPtr = NULL;
   startNode->nextPtr = bNode;
   printf("\n bNode -> %c\n", bNode->data);

   // Insert another node into existing list ('c')
   value = 'c';
   ListNode *cNode = malloc(sizeof(ListNode));
   if (cNode == NULL) return 1;
   cNode->data = value;
   cNode->nextPtr = NULL;
   bNode->nextPtr = cNode;
   printf("\n cNode -> %c\n\n", cNode->data);

   // Print list
   while (startNode != NULL)
   {
      printf("Node %c", startNode->data);
      list_length++;
      if (startNode->nextPtr)
      {
         printf("->");
      }
      startNode = startNode->nextPtr;
   }

   // Delete node ('b')
   char valToDel = 'b';

   if (startNode == NULL) // Check for an empty list
   {
      puts("\n\nEmpty linked list, nothing to delete.\n");
   }
   // if not first node, search
   else if (valToDel == startNode->data)
   {
      ListNode *tempPtr = startNode;
      startNode = startNode->nextPtr;

      // replace existing data inside memory address
      tempPtr->data = ' ';
      free(tempPtr); // puts memory address back into the heap
      tempPtr = NULL;
   }
   // found node to delete or at end
   else
   {
      ListNode *prevPtr = startNode;
      ListNode *currPtr = startNode->nextPtr;
      currPtr = currPtr->nextPtr;
      if (currPtr != NULL)
      {
         ListNode *tempPtr = currPtr; // holding current value to free memory later
         prevPtr->nextPtr = currPtr->nextPtr;
         currPtr = currPtr->nextPtr;

         tempPtr->data = ' ';
         free(tempPtr);
         tempPtr = NULL;
      }
      else
      {
         printf("%c not found\n", valToDel);
      }
   }

   // Print list
   while (startNode != NULL)
   {
      printf("Node %c", startNode->data);
      if (startNode->nextPtr)
      {
         printf("->");
      }
      startNode = startNode->nextPtr;
   }

   // Check results (expected with vToDel = 'b':  c -> a -> NULL)
   if (startNode != NULL &&
       startNode->data == 'c' &&
       startNode->nextPtr != NULL &&
       startNode->nextPtr->data == 'a' &&
       startNode->nextPtr->nextPtr == NULL)
   {
      puts("PASSED");
   }
   else
   {
      puts("FAILED");
   }

   // Free remaining nodes before the program ends
   while (startNode != NULL)
   {
      ListNode *tempPtr = startNode;
      startNode = startNode->nextPtr;

      tempPtr->data = ' ';
      free(tempPtr);
      tempPtr = NULL;
   }

   return 0;
}
