#include <stdio.h>

int main(void)
{
   int input = 0;
   printf("Enter a positive number: ");
   scanf("%i", &input);
   while (input <= 0)
   {
      printf("Try again, enter a positive integer: ");
      scanf("%i", &input);
   }
   if (input > 0)
   {
      int temp_num = 0;
      int sum = 0;
      if (temp_num > 0)
      {
         input = scanf("%i", &temp_num);
      }
      for (int i = 1; i <= input; i++)
      {
         sum += i * i;
         if (i != input)
         {
            printf("%i^2 + ", i);
         }
         else
         {
            printf("%i^2 = %i\n", i, sum);
         }
      }
   }
}