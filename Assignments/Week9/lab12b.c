#include <stdio.h>
#include <string.h>

int main(void)
{
   char source[] = "It was the best of times, it was the worst of times, it was the age of wisdom, it was the age of foolishness...";
   char input[100];
   char *searchPtr = source;
   int count = 0;

   printf("Source:\n%s\n\n", source);
   printf("Please enter a search term: ");
   fgets(input, sizeof(input), stdin);
   printf("-----------------------------------\n");

   // remove the newline saved by fgets()
   input[strcspn(input, "\n")] = '\0';

   // find and print every occurrence of the search term
   while ((searchPtr = strstr(searchPtr, input)) != NULL && input[0] != '\0')
   {
      count++;
      printf("\nInput found, %d time(s)\n", count);
      printf("%s\n", searchPtr);
      searchPtr = searchPtr + 1;
   }
   printf("\n-----------------------------------\n");

   if (count == 0)
   {
      printf("\nThe search term was not found in the source text.\n");
   }

   return 0;
}
