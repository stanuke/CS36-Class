#include <stdio.h>
#include <stdlib.h>

#define class_size 4

typedef struct
{
   unsigned int studentID;
   char lastName[30];
   double score;
} student;

void addToGrades(FILE *file, student *sPtr);
void printStudents(FILE *fptr);

int main(void)
{
   FILE *filePtr;

   student *students_FA2026 = malloc(class_size * sizeof(student));

   addToGrades(filePtr, students_FA2026);
   printStudents(filePtr);
   free(students_FA2026);
   return 0;
}

void addToGrades(FILE *file, student *sPtr)
{
   int i = 0;
   char buffer[100];

   // opens while and truncates any prior existing info in it, truncating meaning overwriting
   if (!(file = fopen("grades.txt", "w")))
   {
      printf("File not acccesible.\n");
   }

   fprintf(file, "studentID, lastName, score\n");
   while (i != class_size)
   {
      student *curr = &sPtr[i];
      printf("Student %d (ID lastName score): ", i + 1);
      // checks whether reading chars in to the buffer is a null pointe ror not
      // fgets within each is a stdin file stream
      if (fgets(buffer, sizeof(buffer), stdin) != NULL)
      {
         int parsed = sscanf(buffer, "%u %s %lf", &curr->studentID, curr->lastName, &curr->score);
         // sscanf returns the number of fields stored and assigned
         if (parsed == 3)
         {
            // write respective arguments to the filePtr path
            fprintf(file, "%u %s %0.2lf\n", curr->studentID, curr->lastName, curr->score);
         }
         else
         {
            printf("Not parsed %i\n", parsed);
         }
      }
      i++;
   }
   fclose(file);
}

void printStudents(FILE *fptr)
{
   // opens the file in read mode
   fptr = fopen("grades.txt", "r");
   char ch;
   while ((ch = fgetc(fptr)) != EOF)
   {
      putchar(ch);
   }
   fclose(fptr);
}