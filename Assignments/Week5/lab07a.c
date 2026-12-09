#include <stdio.h>

unsigned long sum_of_squares(int num, unsigned long sum);

int main(void)
{
   int num = 0;
   printf("Enter a number: ");
   scanf("%i", &num);
   unsigned long result = 0;
   unsigned long sumSquares = sum_of_squares(num, result);
   printf("\nThe sum of squares from %i to %i is %lu \n", num - (num - 1), num, sumSquares);
}

unsigned long sum_of_squares(int num, unsigned long sum)
{
   if (num == 0)
   {
      return sum;
   }
   else
   {
      sum += num * num;
      return sum_of_squares(num -= 1, sum);
   }
}