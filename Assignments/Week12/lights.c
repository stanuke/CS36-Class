#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_LIGHTS 100

typedef enum
{
   ON = 1, // 1
   OFF = 0 // 0
} status_t;

/**
 * @param switch_num switch number
 * @param status use of 1 for on and 0 for off
 * @param next ptr to next light switch
 */
typedef struct
{
   int switch_num;
   int pressed_total;
   status_t status;
} light;

typedef struct
{
   light bulbs[MAX_LIGHTS];
} building;

void printBuildingLights(building *b);
void initBuildingLights(building *b);
void switchLights(building *b, int rounds);
void hitSwitch(light *switch_t);
void lightsOn(building *b);

int largestSwitches(building *b);
const char *getStatus(light sw);

int main(void)
{
   building *c2 = malloc(sizeof(building));
   initBuildingLights(c2);
   printBuildingLights(c2);
   switchLights(c2, 4);

   int largest = largestSwitches(c2);
   printf("Largest Amount of Switches: %i\n", largest);

   // free up memory
   free(c2);
   return 0;
}

void initBuildingLights(building *b)
{
   for (size_t i = 0; i < MAX_LIGHTS; i++)
   {
      b->bulbs[i].switch_num = i;
      b->bulbs[i].status = OFF;
   }
}

void switchLights(building *b, int rounds)
{
   for (int i = 1; i <= rounds; i++)
   {
      printf("\n----- CYCLE: %i -----\n", i);
      for (size_t j = 0; j < MAX_LIGHTS; j++)
      {
         light *hit = &b->bulbs[j];
         if (fmod(j, i) == 0)
         {
            hitSwitch(hit);
         }
      }
      printBuildingLights(b);
   }
}

void printBuildingLights(building *b)
{
   printf("\n------------------------------------------------------------------------------------------------------------------------\n");
   for (size_t i = 0; i < MAX_LIGHTS; i++)
   {
      printf("| %-3zu: %s |", i + 1, getStatus(b->bulbs[i]));
      if (((i + 1) % 10) == 0)
      {
         printf("\n------------------------------------------------------------------------------------------------------------------------\n");
      }
   }
}

int largestSwitches(building *b)
{
   int largest = 0;
   for (size_t i = 0; i < MAX_LIGHTS; i++)
   {
      int pressedTotal = b->bulbs[i].pressed_total;
      if (pressedTotal > largest)
      {
         largest = pressedTotal;
      }
   }
   return largest;
}

/**
 * @param light switch
 * @brief given a switch changes state from on->off & off->on
 */
void hitSwitch(light *switch_t)
{
   switch_t->pressed_total++;
   if (switch_t->status == ON)
   {
      switch_t->status = OFF;
   }
   else
   {
      switch_t->status = ON;
   }
}

const char *getStatus(light sw)
{
   int state = sw.status;
   switch (state)
   {
   case 1: return "ON";
   case 0: return "OFF";
   default: return "UNKNOWN";
   }
}