#include <stdio.h>

void print_square(int size);
void printSquare_char(int size, char character);

int main(void)
{
   int size = 0;
   do
   {
      printf("Enter size of square: ");
      scanf("%i", &size);
   } while (size <= 0);
   print_square(size);

   char symbol;
   do
   {
      printf("Enter size followed by character to be print character square: ");
      scanf(" %i  %c", &size, &symbol);
   } while (size <= 0);
   printSquare_char(size, symbol);
}

void print_square(int size)
{
   for (int i = 0; i < size; i++)
   {
      for (int j = 0; j < size; j++)
      {
         printf("*");
      }
      printf("\n");
   }
   printf("\n");
}

void printSquare_char(int size, char character)
{
   printf("\n");
   for (int i = 0; i < size; i++)
   {
      for (int j = 0; j < size; j++)
      {
         printf("%c", character);
      }
      printf("\n");
   }
   printf("\n");
}