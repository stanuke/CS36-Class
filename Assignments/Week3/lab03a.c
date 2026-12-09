//
//  lab03a.c
//  CS36
//
//  Created by Stanley Huang on 9/3/26.
//
//  Lab 03a - L05 - Iteration & Factorial
//  Write one program that includes both Part 1 and Part 2.
//

#include <limits.h>
#include <stdio.h>

int main(void)
{
   /*
      Part 1 - Largest, 2nd Largest, Smallest, and 2nd Smallest
    */
   int largest = 0;
   int smallest = INT_MAX;

   // initialized for second largest / smallest
   int largest_2nd = INT_MIN;
   int smallest_2nd = 0;
   printf("\n David Huang\n");
   printf("\n------------------- Part 1: Iteration -------------------\n\n");
   // prompts user for 10 inputs
   for (int i = 1; i <= 10; i++)
   {
      printf("Enter %i of 10 non-negative numbers: ", i);
      int user_input = 0;
      int scanf_result = scanf("%i", &user_input);
      while (user_input < 0 || scanf_result <= 0)
      {
         printf("Try again, enter %i of 10 non-negative numbers: ", i);
         scanf_result = scanf("%i", &user_input);
      }

      // checks for largest
      if (user_input < smallest)
      {
         smallest_2nd = smallest;
         smallest = user_input;
      }
      else if (user_input < smallest_2nd)
      {
         smallest_2nd = user_input;
      }
      if (user_input > largest)
      {
         largest_2nd = largest;
         largest = user_input;
      }
      else if (user_input > largest_2nd)
      {
         largest_2nd = user_input;
      }
   }
   printf("\nThe largest number is %i\n", largest);
   printf("The second largest number is %i\n", largest_2nd);
   printf("The smallest number is %i\n", smallest);
   printf("The second smallest number is %i\n", smallest_2nd);

   /*
      Part 2 - Factorial
    */
   printf("\n------------------- Part 2: Factorial -------------------\n\n");
   int user_input = 0;
   int factorial_result = 1;
   do
   {
      printf("Enter a number between 1-10, I'll find the factorial: ");
      scanf("%i", &user_input);
   } while (user_input < 1 || user_input > 10);
   for (int i = 0; i < user_input; i++)
   {
      factorial_result *= user_input - i;
   }
   printf("The factorial of %i is %i\n", user_input, factorial_result);
   return 0;
}
