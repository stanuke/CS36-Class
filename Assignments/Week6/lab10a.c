#include <stddef.h>
#include <stdio.h>

void print_array(const int arr[], int size);

int main(void)
{
   // Primitive Variables
   int num = 7;
   double numDouble = 831034;
   char c = 'T';

   // Pointer Variables
   int *numPtr = &num;
   double *doublePtr = &numDouble;
   char *charPtr = &c;

   printf("\n----------------- Part One -----------------\n\n");
   printf("Explaination: Outputs the hexadecimal value of stored pointer variable addresses.\n");
   printf("int pointer: %p\n", numPtr);
   printf("doublepointer: %p\n", doublePtr);
   printf("char pointer: %p\n\n", charPtr);

   printf("\nExplaination: Prints the pointer values by de-referencing stored memory address of primitive variables. \n");
   printf("int pointer value: %i\n", *numPtr);
   printf("doublepointer value: %0.4f\n", *doublePtr);
   printf("char pointer value: %c\n\n", *charPtr);

   printf("\nExplaination: Output uses sizeof function, after de-referencing pointers, to print the sizeof the value of the pointer variable (in bytes).\n");
   printf("- int pointer: %zu\n", (sizeof(*numPtr)));
   printf("- doublepointer: %zu\n", (sizeof(*doublePtr)));
   printf("- char pointer: %zu\n\n", (sizeof(*charPtr)));

   printf("\nExplaination: Output shown prints memory sizes of primititive variable values. \n");
   printf("- int pointer: %zu\n", (sizeof(num)));
   printf("- doublepointer: %zu\n", (sizeof(numDouble)));
   printf("- char pointer: %zu\n\n", (sizeof(c)));

   printf("----------------- Part Two -----------------\n\n");
   int arr[] = {5, 6, 1, 20, 140};
   printf("- Size of arr in bytes: %zu \n", sizeof(arr));
   printf("- Number of elements in array: %zu \n", (sizeof(arr) / sizeof(int)));
   printf("\nExplaination: we get the total elements in the array.\nSince, we know that sizeof(arg) will return the total amount of bytes being used.\nWe can divide the sizeof(structure) by sizeof(primitive type) in this case int. Which will return the total amount of elements in the array.\n");

   int size = sizeof(arr) / sizeof(int);
   printf("\nExplaination: print_array function: takes two arguments 1) const integer array and 2) size of array.\nThe function uses the given size parameter and array to print out the value at each specific array.\n");
   print_array(arr, size);
}

void print_array(const int arr[], int size)
{
   printf("- Array Elements: {");
   for (int i = 0; i < size; i++)
   {
      printf("%i", arr[i]);
      if (i != size - 1)
      {
         printf(", ");
      }
   }
   printf("}\n\n");
}