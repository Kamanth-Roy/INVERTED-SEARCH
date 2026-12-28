#include "inverted.h"
#include <sys/stat.h>

void *allocate(size_t size)
{
    void *ptr = calloc(1, size);
    if (ptr == NULL)
    {
        perror("Memory allocation failed");
        exit(EXIT_FAILURE);
    }
    return ptr;
}

/* Detect aliases such as file.txt and ./file.txt, including hard links. */
int same_file(const char *first, const char *second)
{
    struct stat a, b;

    if (strcmp(first, second) == 0)
        return 1;

    return stat(first, &a) == 0 && stat(second, &b) == 0 &&
           a.st_dev == b.st_dev && a.st_ino == b.st_ino;
}

/* Filename length and extension checks, also used by the backup loader. */
int valid_filename(const char *filename)
{
    size_t length = strlen(filename);

    return length >= 5 && length < LEN &&
           strcmp(filename + length - 4, ".txt") == 0 &&
           strpbrk(filename, "\r\n") == NULL;
}

FileNode *find_file(FileNode *head, const char *filename)
{
    while (head != NULL)
    {
        if (same_file(head->filename, filename))
            return head;
        head = head->next;
    }
    return NULL;
}

/* Append a filename already validated by the caller. */
FileNode *append_file(FileNode **head, const char *filename, int indexed)
{
    FileNode *node = allocate(sizeof(FileNode));
    strcpy(node->filename, filename);
    node->indexed = indexed;

    if (*head == NULL)
        *head = node;
    else
    {
        FileNode *last = *head;
        while (last->next != NULL)
            last = last->next;
        last->next = node;
    }
    return node;
}

int add_file(FileNode **head, const char *filename)
{
    struct stat info;

    if (!valid_filename(filename))
    {
        printf("Invalid .txt filename: %s\n", filename);
        return 0;
    }

    if (find_file(*head, filename) != NULL)
    {
        printf("Duplicate file: %s\n", filename);
        return 0;
    }

    if (stat(filename, &info) != 0 || !S_ISREG(info.st_mode))
    {
        printf("File does not exist or is not a regular file: %s\n", filename);
        return 0;
    }

    FILE *fp = fopen(filename, "r");
    if (fp == NULL)
    {
        perror(filename);
        return 0;
    }

    int ch;
    do
    {
        ch = fgetc(fp);
    } while (ch != EOF && isspace((unsigned char)ch));

    int read_error = ferror(fp);
    fclose(fp);

    if (read_error)
    {
        printf("Cannot read file: %s\n", filename);
        return 0;
    }
    if (ch == EOF)
    {
        printf("Empty file: %s\n", filename);
        return 0;
    }

    append_file(head, filename, 0);

    printf("Added file: %s\n", filename);
    return 1;
}

int database_empty(MainNode *table[])
{
    for (int i = 0; i < SIZE; i++)
    {
        if (table[i] != NULL)
            return 0;
    }
    return 1;
}

void free_table(MainNode *table[])
{
    for (int i = 0; i < SIZE; i++)
    {
        MainNode *main_node = table[i];

        while (main_node != NULL)
        {
            SubNode *sub_node = main_node->sub_link;

            while (sub_node != NULL)
            {
                SubNode *next = sub_node->next;
                free(sub_node);
                sub_node = next;
            }

            MainNode *next = main_node->main_link;
            free(main_node);
            main_node = next;
        }
        table[i] = NULL;
    }
}

void free_files(FileNode *head)
{
    while (head != NULL)
    {
        FileNode *next = head->next;
        free(head);
        head = next;
    }
}
