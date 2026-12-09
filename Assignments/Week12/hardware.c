#include <stdio.h>
#include <stdlib.h>

#define MAX_RECORDS 100

// Equipment record information
typedef struct
{
    unsigned int record;
    char toolName[20];
    unsigned int quantity;
    double cost;
} Record;

// Prototypes
void enterChoice(FILE *fptr);
unsigned int sortRecords(FILE *fptr);
int addRecord(FILE *fptr);
int deleteRecord(FILE *fptr);
int initRecords(FILE *fptr);
void printRecords(FILE *fptr);
unsigned int readRecordNum(void);

int main(void)
{
    // open the file once and share this one stream with every function
    // "b" is ignored on macOS (UNIX), but Windows (DOS) needs it to turn off text mode translation
    FILE *f = fopen("hardware.dat", "wb+");
    if (f == NULL)
    {
        puts("Error file couldn't open");
        return 1;
    }

    initRecords(f);
    enterChoice(f);
    fclose(f);
    return 0;
}

void enterChoice(FILE *fptr)
{
    char buffer[100];
    unsigned int input = 0;

    // keep showing the menu until the user exits
    do
    {
        printf("%s", "\nEnter request\n"
                     "0 - Erase entire equipment database\n"
                     "1 - Add new record to database\n"
                     "2 - Display Equipment Logs\n"
                     "3 - Delete Record\n"
                     "4 - Exit request\n"
                     "? ");

        // read the whole line so no '\n' is left behind for the next fgets
        if (fgets(buffer, sizeof(buffer), stdin) == NULL)
        {
            break;
        }
        if (sscanf(buffer, "%u", &input) != 1)
        {
            puts("Invalid choice");
            continue;
        }

        switch (input)
        {
            case 0:
            {
                initRecords(fptr);
                puts("\nDeleted all equipment records in database");
                break;
            }
            case 1:
            {
                if (addRecord(fptr))
                {
                    puts("Record added");
                }
                break;
            }
            case 2:
            {
                printRecords(fptr);
                break;
            }
            case 3:
            {
                if (deleteRecord(fptr))
                {
                    puts("Deleted Record");
                }
                break;
            }
            case 4:
            {
                puts("Exited");
                break;
            }
            default:
            {
                puts("Invalid choice");
                break;
            }
        }
    } while (input != 4);
}

// reads a record number from the user, returns 0 if invalid
unsigned int readRecordNum(void)
{
    char buffer[100];
    unsigned int recordNum;

    if (fgets(buffer, sizeof(buffer), stdin) == NULL ||
        sscanf(buffer, "%u", &recordNum) != 1 ||
        recordNum < 1 || recordNum > MAX_RECORDS)
    {
        printf("Record # must be 1-%d\n", MAX_RECORDS);
        return 0;
    }
    return recordNum;
}

int addRecord(FILE *fptr)
{
    char buffer[100];
    Record new = {0};

    printf("Enter new record (record #, tool name - 19 chars max, quantity, cost)\n? ");
    if (fgets(buffer, sizeof(buffer), stdin) == NULL ||
        sscanf(buffer, "%u %19s %u %lf", &new.record, new.toolName, &new.quantity, &new.cost) != 4)
    {
        puts("Invalid record");
        return 0;
    }
    if (new.record < 1 || new.record > MAX_RECORDS)
    {
        printf("Record # must be 1-%d\n", MAX_RECORDS);
        return 0;
    }

    // read whatever is currently in that slot
    fseek(fptr, (new.record - 1) * sizeof(Record), SEEK_SET);
    Record temp;
    fread(&temp, sizeof(Record), 1, fptr);

    if (temp.record != 0)
    {
        printf("Record #%u already exists.\n", new.record);
        return 0;
    }

    // fread moved the position forward, so seek back before writing
    fseek(fptr, (new.record - 1) * sizeof(Record), SEEK_SET);
    fwrite(&new, sizeof(Record), 1, fptr);
    return 1;
}

int deleteRecord(FILE *fptr)
{
    printf("Enter record number to delete (1-%d): ", MAX_RECORDS);
    unsigned int recordNum = readRecordNum();
    if (recordNum == 0)
    {
        return 0;
    }

    fseek(fptr, (recordNum - 1) * sizeof(Record), SEEK_SET);
    Record read;
    fread(&read, sizeof(Record), 1, fptr);

    if (read.record == 0)
    {
        printf("Record #%u does not exist.\n", recordNum);
        return 0;
    }

    // replace existing record with a blank record
    fseek(fptr, (recordNum - 1) * sizeof(Record), SEEK_SET);
    Record blank = {0};
    fwrite(&blank, sizeof(Record), 1, fptr);
    return 1;
}

int initRecords(FILE *fptr)
{
    Record temp = {0};

    // start from the beginning so a re-init overwrites instead of appending
    rewind(fptr);
    for (size_t i = 0; i < MAX_RECORDS; i++)
    {
        fwrite(&temp, sizeof(Record), 1, fptr);
    }
    fflush(fptr);
    return 1;
}

void printRecords(FILE *fptr)
{
    Record temp;

    rewind(fptr);
    printf("%-8s %-20s %-10s %s\n", "Record#", "Tool Name", "Quantity", "Cost");

    // fread returns the number of items read, 0 once there's nothing left
    while (fread(&temp, sizeof(Record), 1, fptr) == 1)
    {
        // skip empty slots
        if (temp.record != 0)
        {
            printf("%-8u %-20s %-10u $%.2f\n", temp.record, temp.toolName, temp.quantity, temp.cost);
        }
    }
}
