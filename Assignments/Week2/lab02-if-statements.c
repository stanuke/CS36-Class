//
//  lab02-if-statements.c
//  CS36
//
//  Created by Stanley Huang on 8/27/26.
//
#include <stdio.h>
int main(void)
{
   printf("\nEnter two integers for me to evaluate: ");

   int num1 = 0, num2 = 0;

   int temp = scanf("%i %i", &num1, &num2); // variable overloading
   if (num1 != num2)
   {
      printf("\n%i is not equal to %i\n", num1, num2);
      if (num1 > num2)
      {
         printf("%i is greater than %i\n", num1, num2);
         printf("%i is greater than or equal to %i\n", num1, num2);
      }
      else
      {
         printf("%i is less than %i\n", num1, num2);
         printf("%i is less than or equal to %i\n", num1, num2);
      }
   }
   else
   {
      printf("\n%i is equal to %i\n", num1, num2);
      printf("%i is less than or equal to %i\n", num1, num2);
      printf("%i is greater than or equal to %i\n", num1, num2);
   }
}
