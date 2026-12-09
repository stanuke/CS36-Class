#include <limits.h> // INT_MIN
#include <stdio.h>

// Symbolic Constant for theArray[]
#define SIZE 20

// Function Prototypes
int sumArray(const int[], size_t);
void sortArray(int[], size_t);
int findLargest(const int[], size_t);
void printArray(const int[], size_t);

int main()
{
   int theArray[SIZE] = {5, 8, 3, 9, 14, 2, 5, 1, 15, 0,
                         5, 7, 2, 8, 11, 10, 9, 2, 1, 7};

   // Print array
   puts("\n--------------------------------------\n");
   puts("The original array: ");
   printArray(theArray, SIZE);
   puts("\n--------------------------------------\n");

   // Sum the array
   int sum = sumArray(theArray, SIZE);
   printf("The sum of all elements in the array is: %i", sum);
   puts("\n\n--------------------------------------\n");

   // Find largest
   int largest = findLargest(theArray, SIZE);
   printf("The largest number in the array is: %i", largest);
   puts("\n\n--------------------------------------\n");

   // Sort and print the array
   puts("Here is the array sorted:");
   sortArray(theArray, SIZE);
   printArray(theArray, SIZE);
   puts("\n--------------------------------------\n");
} // end main()

// Function Definitions
int sumArray(const int toSum[], size_t theSize)
{
   int result = 0;
   for (size_t i = 0; i < theSize; i++)
   {
      result += toSum[i];
   }
   return result;
} // end sumArray()

int findLargest(const int toFind[], size_t theSize)
{
   int largest = INT_MIN;
   for (size_t i = 0; i < theSize; i++)
   {
      if (toFind[i] > largest)
      {
         largest = toFind[i];
      }
   }
   return largest;
} // end findLargest()

void sortArray(int toSort[], size_t theSize)
{
   // selection sort
   int smallest = 0;
   for (size_t i = 0; i < theSize; i++)
   {
      for (size_t j = i + 1; j < theSize; j++)
      {
         if (toSort[j] < toSort[i])
         {
            // swaps smallest element in array
            smallest = toSort[j];
            toSort[j] = toSort[i];
            toSort[i] = smallest;
         }
      }
   }
} // end sortArray()

void printArray(const int toPrint[], size_t theSize)
{
   printf("\n%s%9s\t|\t%s%9s\n", "Element", "Value", "Element", "Value");

   size_t halfSize = theSize / 2;
   for (size_t j = 0; j < halfSize; ++j)
   {
      printf("%7lu%9d    |", j, toPrint[j]);
      printf("%10lu%9d\n", (j + halfSize), toPrint[j + halfSize]);
   }
} // end printArray()