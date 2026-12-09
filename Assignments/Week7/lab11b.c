#include <stdio.h>
#include <stdlib.h>

int main(void)
{
   double *input = (double *)malloc(sizeof(double));
   double *ave = (double *)malloc(sizeof(double));

   int *count = (int *)malloc(sizeof(int));
   double *sum = (double *)malloc(sizeof(double));

   *sum = 0;
   *count = 0;

   do
   {
      printf("Enter a value (-1 to stop): ");
      scanf("%lf", input);
      if (*input != -1)
      {
         (*count)++;
         *sum += *input;
      }

   } while (*input != -1);

   *ave = *sum / *count;
   printf("Average: %.2f\n", *ave);
   printf("%d values entered\n\n", *count);

   // return memory back to garbage addresses
   free(input);
   free(ave);
   free(count);
   free(sum);
}