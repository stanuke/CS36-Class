#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

void print_array(char **arr, int size);

int main(int argc, char *argv[])
{
    if (argc < 3)
    {
        fprintf(stderr, "Usage: %s <n> <first name>\n", argv[0]);
        return 1;
    }

    int n = atoi(argv[1]);
    assert(n > 4);

    printf("size: %d\n", n);
    printf("name: %s\n\n", argv[2]);

    char **names = calloc(n, sizeof(char *));
    if (names == NULL)
    {
        fprintf(stderr, "Unable to allocate memory\n");
        return 1;
    }

    for (int i = 0; i < n; i++)
    {
        names[i] = argv[2];
    }
    print_array(names, n);

    char **resized_names = realloc(names, 2 * n * sizeof(char *));
    if (resized_names == NULL)
    {
        fprintf(stderr, "Unable to allocate memory\n");
        free(names);
        return 1;
    }
    names = resized_names;

    for (int i = n; i < 2 * n; i++)
    {
        names[i] = "Huang";
    }
    print_array(names, 2 * n);

    free(names);
    return 0;
}

void print_array(char **arr, int size)
{
    printf("Array of size %d:\n", size);
    for (int i = 0; i < size; i++)
    {
        printf("%s\n", arr[i]);
    }
    printf("\n");
}
