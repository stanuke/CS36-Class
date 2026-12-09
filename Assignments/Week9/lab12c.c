#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
   char text[100];

   printf("Enter a line of text to print from the outside toward the center: ");
   fgets(text, sizeof(text), stdin);
   text[strcspn(text, "\n")] = '\0';

   int textLength = strlen(text);

   printf("\nThe characters below alternate from the beginning and end of your text:\n");
   for (int i = 0; i < textLength / 2; i++)
   {
      printf("%c%c", text[i], text[textLength - 1 - i]);
   }

   // print the center character when the string has an odd length
   if (textLength % 2 != 0)
   {
      printf("%c", text[textLength / 2]);
   }
   printf("\n");

   char character;

   printf("\nEnter one character to test with each required ctype library function: ");
   scanf(" %c", &character);

   printf("\nThe results of the character tests are:\n");
   printf("%c is %sblank\n", character, isblank(character) ? "" : "NOT ");
   printf("%c is %sa digit\n", character, isdigit(character) ? "" : "NOT ");
   printf("%c is %sa letter (alpha)\n", character, isalpha(character) ? "" : "NOT ");
   printf("%c is %salphanumeric\n", character, isalnum(character) ? "" : "NOT ");
   printf("%c is %sa hexadecimal digit\n", character, isxdigit(character) ? "" : "NOT ");
   printf("%c is %slowercase\n", character, islower(character) ? "" : "NOT ");
   printf("%c is %suppercase\n", character, isupper(character) ? "" : "NOT ");
   printf("%c is %swhite-space\n", character, isspace(character) ? "" : "NOT ");

   char numberString[100];
   char clearNewline[2];

   // clear the newline left in the input stream by scanf()
   fgets(clearNewline, sizeof(clearNewline), stdin);

   printf("\nEnter a number to store as a string and convert to a double: ");
   fgets(numberString, sizeof(numberString), stdin);

   double number = strtod(numberString, NULL);
   printf("The number converted with strtod() is: %f\n", number);

   return 0;
}
