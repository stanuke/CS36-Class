#include <stdio.h>

int doubleNumber(int number);
int squareNumber(int number);
int cubeNumber(int number);
int multiplyByTen(int number);

int main(void)
{
    int number;
    int choice;
    int (*operations[4])(int) = {
        doubleNumber, squareNumber, cubeNumber, multiplyByTen};

    printf("Please enter an integer: ");
    if (scanf("%d", &number) != 1)
    {
        printf("Invalid integer.\n");
        return 1;
    }

    printf("\nChoose one:\n");
    printf("    1 - double your number\n");
    printf("    2 - square your number\n");
    printf("    3 - cube your number\n");
    printf("    4 - multiply your number by 10\n");
    printf("\nYour choice: ");

    if (scanf("%d", &choice) != 1 || choice < 1 || choice > 4)
    {
        printf("Invalid choice. Please choose a number from 1 to 4.\n");
        return 1;
    }

    printf("\nOutput: %d\n", operations[choice - 1](number));

    return 0;
}

int doubleNumber(int number)
{
    return number * 2;
}

int squareNumber(int number)
{
    return number * number;
}

int cubeNumber(int number)
{
    return number * number * number;
}

int multiplyByTen(int number)
{
    return number * 10;
}
