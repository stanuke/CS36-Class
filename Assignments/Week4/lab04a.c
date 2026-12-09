
#include <stdio.h>
double toCelsius(double temperature);
double toFahrenheit(double temperature);

int main(void)
{
   printf("David H's Temp Conversion\n\n");
   printf("Celsius to Fahrenheit\n");
   for (double i = 0; i <= 100; i += 10)
   {
      printf("%6.1f %9.1f\n", i, toFahrenheit(i));
   }
   printf("\nFahrenheit to Celsius\n");
   for (double i = 32; i <= 212; i += 20)
   {
      printf("%6.1f %9.1f\n", i, toCelsius(i));
   }
}

double toCelsius(double fahrenheit)
{
   return (fahrenheit - 32) * 5 / 9;
}

double toFahrenheit(double celsius)
{
   return ((celsius * 9 / 5) + 32);
}