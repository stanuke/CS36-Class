/* ============================================================
   CS 36 - Lab 02c: Control Structures I

   Instructions: Complete the 3 TODOs below. Use only what we've
   covered so far (if, if...else, logical operators, switch).
   ============================================================ */

#include <stdio.h>

int main()
{
   /* ---------------------------------------------------------
      PART 1: if / else if / else  -  Letter Grade
      --------------------------------------------------------- */
   int grade = 0;
   printf("Enter a numeric grade (0-100): ");
   int temp = scanf("%d", &grade);

   /* TODO 1:
      Write an if / else if / else chain that prints the letter
      grade on its own line, formatted exactly like this:

         Letter grade: A

      Use this scale:
         grade >= 90        -> A
         grade >= 80        -> B
         grade >= 70        -> C
         grade >= 60        -> D
         anything else      -> F
   */
   if (grade >= 90)
   {
      printf("A\n");
   }
   else if (grade >= 80)
   {
      printf("B\n");
   }
   else if (grade >= 70)
   {
      printf("C\n");
   }
   else if (grade >= 60)
   {
      printf("D\n");
   }
   else
   {
      printf("F\n");
   }

   /* ---------------------------------------------------------
      PART 2: Logical Operators  -  Probation Check
      --------------------------------------------------------- */
   int attendance = 0;
   printf("Enter attendance percentage (0-100): ");
   temp = scanf("%d", &attendance);

   /* TODO 2:
      A student is "On Probation" if their grade is below 60
      OR their attendance is below 70. Otherwise they are in
      "Good Standing".

      Use a logical operator (|| or &&) and print exactly one
      of the following lines:

         Status: On Probation
         Status: Good Standing
   */
   if (grade < 60 || attendance < 70)
   {
      printf("Status: ON Probation\n");
   }
   else
   {
      printf("Status: Good Standing\n");
   }

   /* ---------------------------------------------------------
      PART 3: switch  -  Day of the Week
      --------------------------------------------------------- */
   int day = 0;
   printf("Enter a day number (1-7, 1 = Sunday): ");
   temp = scanf("%d", &day);

   /* TODO 3:
      Write a switch statement on 'day' that prints the day's
      name, for example:

         Day: Wednesday

      Days 1 (Sunday) and 7 (Saturday) are weekend days. After
      printing the day name for EITHER of those two cases, also
      print:

         It's the weekend!

      (Hint: this is the same "stacked case labels" trick from
      the switch example in class - two case labels sharing one
      block of code before the .)

      If the number entered isn't 1-7, use default: to print:

         Invalid day
   */
   switch (day)
   {
   case 1:
   case 7:
      if (day == 1)
         printf("Sunday\n");
      else if (day == 7)
         printf("Saturday\n");
      printf("It's the weekend!\n");

   case 2:
      printf("Monday\n");

   case 3:
      printf("Tuesday\n");

   case 4:
      printf("Wednesday\n");

   case 5:
      printf("Thursday\n");

   case 6:
      printf("Friday\n");

   default:
      printf("Invalid day\n");
   }
   return 0;
}
