#include <stdio.h>
#include <stdlib.h>

int main(void)
{
   int hex = 0;
   char s[20] = "";

   printf("Enter a hexadecimal number: ");
   scanf(" %x", &hex);

   printf("\nEnter a string: ");
   scanf(" %[^a]", s);

   printf("\nhex is: 0X%X\n", hex);
   printf("string is: %s\n", s);
}