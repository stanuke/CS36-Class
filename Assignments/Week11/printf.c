#include <stdio.h>
#include <stdlib.h>

int main(void)
{
   // Part 1
   int a = 1427;
   double b = 1427.0;

   printf("a in a octal is: 0%o\n", a);
   printf("a in hexadecimal is: 0x%x\n", a);
   printf("a in hexadecimal is also: 0X%X\n\n", a);

   printf("b without a decimal point is: %g\n", b);
   printf("b with two digits after the decimal point is: %.2f\n\n", b);

   // Part 2
   int c = 873;
   double d = 123.94536;
   char e[] = "Star Wars: A New Hope";

   printf("c with four digits of precision is: %.4d\n", c);
   printf("c with nine digits of precision is: %.9d\n\n", c);

   printf("d with three digits of precision is: %.3f\n", d);
   printf("d in scentific notation with three digits of precision is: %.3e\n", d);
   printf("d printed and rounded to: %.0lf\n", d);

   printf("e but only the first 9 characters is: %.9s\n", e);
}