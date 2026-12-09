#include <stdbool.h>
#include <stdio.h>

bool isCombination(int value);

int main(void)
{
   int value = 0;
   int greatest = 0;
   int consecutive = 0;

   bool solved = false;

   while (!solved)
   {
      if (!isCombination(value))
      {
         greatest = value;
         consecutive = 0;
      }
      else
      {
         consecutive++;
         if (consecutive == 5) break;
      }
      value++;
   }
   printf("Largest: %d\n", greatest);
}

bool isCombination(int value)
{
   while (value >= 0)
   {
      if (value % 8 == 0) return true;
      value -= 5;
   }
   return false;
}

/*
Boba Fett: 1 & 3 are false
Mace Windu: 1 & 2 are false
C3PO: 1 & 3 are false
*/