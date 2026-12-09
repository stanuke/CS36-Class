#include <stdio.h>

int multiple(int);
void displayBits(int num);

int main()
{
   int y = 0;

   printf("%s", "\nEnter an integer between 1 and 32000: ");
   scanf("%i", &y);
   puts("");

   // accepts any value from multiple function except 0
   // returns
   if (multiple(y))
   {
      printf("%i is a multiple of X\n\n", y);
   }
   else
   {
      printf("%i is not a multiple of X\n\n", y);
   }
   //    displayBits(y);
} // end main()

/**
 * Calculates whether the number is a multiple of 1024 (2^10)
 *
 * @param int num: integer num
 * @return 1 (valid multiple), otherwise 0 (invalid).
 */
int multiple(int num)
{
   // initalize a mask bit variable to modify bit values without changing num bit values
   // mult is initalized to 1 for true for our return value
   int mask = 1;
   int mult = 1;

   /*
        - iterates checks a total of 10 bits of our number while mult is not 0
        - note each iteation changes i by a pre-increment of 1
        - and if each bit, from 1-10 inclusive, and num aren't 0 then it's not a multiple of x
        - so then mult is assigned to 0 (false)
        - otherwise mask is doubled using a left shift - 1->2->4->8...
        - until we get through the entirety of our for loop counter
   */
   for (int i = 1; (i <= 10) && (mult != 0); ++i)
   {
      if ((num & mask) != 0)
      {
         mult = 0;
      }
      mask <<= 1;
      //   mask <<= 2;
      //   printf("Iteration #%i & Mask Value: %i\n", i, mask);
   }
   //    printf("Multiple Value: %i\n", mult);
   return mult;
} // end multiple()

// Answer: The multiple of X is 1024 or 2^10.

// Helper Code (ignore)
void displayBits(int num)
{
   for (int i = 0; i < 104; i++)
   {
      printf("-");
   }
   printf("\nIndex: ");
   for (int i = 0; i < 32; i++)
   {
      printf("|%2i", i);
   }
   printf("|\n");
   // display all 32 bits - 32 bits / 8 bits = 4 bytes
   printf("%7s", "Bits: ");
   for (int i = 0; i <= 31; ++i)
   {
      if (i == 0) printf("|");
      printf("%2d|", (num >> i) & 1);
   }
   printf("\n");
   for (int i = 0; i < 104; i++)
   {
      printf("-");
   }
   printf("\n");
}