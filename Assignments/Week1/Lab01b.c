//
//  division.c
//  CS36
//
//  Created by Stanley Huang on 8/22/26.
//
#include <stdio.h>
int main (void){
    // Part 1
    printf("---Part 1-------------\n \n  * \n ***  \n*****\n");
    // Part 2 Division & Remainder
    
    
    int dividend = 17 / 5;
    int remainder = 17 % 5;
    printf("\n---Part 2-------------\n\n17 / 5 is %i remainder %i\n", dividend, remainder);
    
    // Part 3 Circle Info
    float pi = 3.14;
    int radius;
    printf("\n---Part 3-------------\n\n");
    printf("Enter the radius of a circle: ");
    scanf("%d", &radius);
    printf("\nRadius is %d\n", radius);
    printf("Diameter is %d\n", radius*2);
    printf("Circumference is %.2f\n", 2*pi*radius);
    printf("Area is %.2f\n", pi*radius*radius);
}
