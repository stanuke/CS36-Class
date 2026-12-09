#include <stdio.h>

#define SIZE 10

// Function prototypes --do not change--
void printArray_with_pointer(const int *, int);
void find_two_largest(const int *, int, int *, int *);
void find_ave_sum(const int *, int, double *, int *);

int main()
{
   // initialize array
   int theArray[SIZE] = {11, 5, 2, 9, 15, 3, 8, 21, 4, 38};

   puts("\nThe array: ");
   printArray_with_pointer(theArray, SIZE);

   // find largest and second largest
   int index_of_largest = 0;
   int index_of_2nd_largest = 0;
   find_two_largest(theArray, SIZE, &index_of_largest, &index_of_2nd_largest);

   printf("Largest: %d\n", theArray[index_of_largest]);
   printf("Second Largest: %d\n", theArray[index_of_2nd_largest]);

   // find average and sum
   double ave = 0;
   int sum = 0;
   find_ave_sum(theArray, SIZE, &ave, &sum);
   printf("Average of Array: %.2f\n", ave);

   printf("Array Sum: %i\n", sum);

} // end main()

void printArray_with_pointer(const int *arrayPtr, int theSize)
{
   for (size_t i = 0; i < theSize; i++)
   {
      printf("%i", arrayPtr[i]);
      if (i != 1 && i < theSize - 1)
      {
         printf(", ");
      }
   }
   printf("\n");
}

void find_two_largest(const int *arrayPtr, int theSize, int *large1_index, int *large2_index)
{
   // deference index pointers to initlize values @memory address
   if (arrayPtr[0] > arrayPtr[1])
   {
      *large1_index = 0;
      *large2_index = 1;
   }
   else
   {
      *large1_index = 1;
      *large2_index = 0;
   }

   for (int i = 2; i < theSize; i++)
   {
      if (arrayPtr[i] > arrayPtr[*large1_index])
      {
         *large2_index = *large1_index;
         *large1_index = i;
      }
      else if (arrayPtr[i] > arrayPtr[*large2_index])
      {
         *large2_index = i;
      }
   }
}

void find_ave_sum(const int *arrayPtr, int theSize, double *theAve, int *theSum)
{
   for (size_t i = 0; i < theSize; i++)
   {
      *theSum += arrayPtr[i];
   }
   *theAve = (*theSum / theSize);
}
