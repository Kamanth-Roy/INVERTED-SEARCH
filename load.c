#define _POSIX_C_SOURCE 200809L
#include "inverted.h"
#include <stdint.h>
#include <sys/stat.h>

/* Read one semicolon-terminated field. Unlike strtok, this preserves
   empty fields and detects a missing separator. */
static char *next_field(char **cursor)
{
    char *field = *cursor;
    char *end = strchr(field, ';');

    if (end == NULL)
        return NULL;

    *end = '\0';
    *cursor = end + 1;
    return field;
}

/* Convert decimal text without accepting negatives, junk or overflow. */
static int read_count(const char *text, size_t *value)
{
    if (text == NULL || *text == '\0')
        return 0;

    *value = 0;
    while (*text != '\0')
    {
        if (*text < '0' || *text > '9')
            return 0;

        size_t digit = (size_t)(*text - '0');
        if (*value > (SIZE_MAX - digit) / 10)
            return 0;

        *value = *value * 10 + digit;
        text++;
    }
    return 1;
}

/* Decode our backup fields. Legacy uploaded backups used literal text. */
static int decode_field(char *text, int escaped)
{
    if (text == NULL)
        return 0;
    if (!escaped)
        return 1;

    char *out = text;

    while (*text != '\0')
    {
        if (*text == '%')
        {
            if (strncmp(text, "%3B", 3) == 0)
                *out++ = ';';
            else if (strncmp(text, "%25", 3) == 0)
                *out++ = '%';
            else
                return 0;

            text += 3;
        }
        else
            *out++ = *text++;
    }

    *out = '\0';
    return 1;
}

/* Validate one word record, then rebuild it using the normal insertion
   function. All changes are made to temporary structures. */
static int load_record(char *line, MainNode *pending[],
                       FileNode **files, int escaped)
{
    if (line[0] != '#')
        return 0;

    char *cursor = line + 1;
    size_t index, file_count, word_count;

    if (!read_count(next_field(&cursor), &index) || index >= SIZE)
        return 0;

    char *word = next_field(&cursor);
    if (!decode_field(word, escaped) || word[0] == '\0' ||
        strlen(word) >= LEN || strpbrk(word, " \t\r\n\v\f") != NULL)
        return 0;

    normalize_word(word);
    if ((size_t)hash_index(word) != index || find_word(pending, word) != NULL)
        return 0;

    if (!read_count(next_field(&cursor), &file_count) || file_count == 0)
        return 0;

    for (size_t i = 0; i < file_count; i++)
    {
        char *filename = next_field(&cursor);
        if (!decode_field(filename, escaped) || !valid_filename(filename) ||
            !read_count(next_field(&cursor), &word_count) || word_count == 0)
            return 0;

        /* A restored file need not still exist on disk. Its name and
           counts are in the backup. Reject ambiguous alias filenames. */
        FileNode *file = find_file(*files, filename);

        if (file == NULL)
            append_file(files, filename, 1);
        else if (strcmp(file->filename, filename) != 0)
            return 0;

        /* Reject duplicate file entries under the same word. */
        MainNode *node = find_word(pending, word);
        if (node != NULL)
        {
            for (SubNode *sub = node->sub_link; sub != NULL; sub = sub->next)
                if (strcmp(sub->filename, filename) == 0)
                    return 0;
        }

        if (!store_word(pending, word, filename, word_count))
            return 0;
    }

    /* Extra fields or incomplete records are invalid. */
    return *cursor == '\0';
}

int load_database(MainNode *table[], FileNode **head, const char *filename)
{
    struct stat info;
    if (stat(filename, &info) != 0 || !S_ISREG(info.st_mode))
    {
        puts("Cannot load backup: file does not exist or is not regular.");
        return 0;
    }

    FILE *fp = fopen(filename, "r");
    if (fp == NULL)
    {
        perror("Cannot open backup");
        return 0;
    }

    MainNode *pending[SIZE] = {NULL};
    FileNode *files = NULL;
    char *line = NULL;
    size_t capacity = 0;
    ssize_t length;
    size_t line_number = 0;
    int versioned = 0;
    int ended = 0;
    int valid = 1;

    /* getline handles words occurring in many files (long records). */
    while ((length = getline(&line, &capacity, fp)) >= 0)
    {
        line_number++;

        if (memchr(line, '\0', (size_t)length) != NULL)
        {
            valid = 0;
            break;
        }

        /* Handle both Linux and Windows line endings. */
        while (length > 0 &&
               (line[length - 1] == '\n' || line[length - 1] == '\r'))
            line[--length] = '\0';

        if (line_number == 1 && strcmp(line, "INVERTED_INDEX_V1") == 0)
        {
            versioned = 1;
            continue;
        }

        if (ended)
        {
            valid = 0;
            break;
        }

        if (versioned && strcmp(line, "END") == 0)
        {
            ended = 1;
            continue;
        }

        if (!load_record(line, pending, &files, versioned))
        {
            valid = 0;
            break;
        }
    }

    if (ferror(fp) || !feof(fp))
        valid = 0;
    if (fclose(fp) != 0)
        valid = 0;

    free(line);

    if (!valid || (versioned && !ended) || database_empty(pending))
    {
        printf("Invalid or incomplete backup (near line %zu). "
               "Existing database unchanged.\n", line_number);
        free_table(pending);
        free_files(files);
        return 0;
    }

    /* Replace the live database only after the entire file is valid.
       Rebuilding the file list prevents duplicate indexing after load. */
    free_table(table);
    free_files(*head);

    for (int i = 0; i < SIZE; i++)
        table[i] = pending[i];

    *head = files;

    printf("Database loaded successfully from %s\n", filename);
    puts("Restored file list is active. Use Update to add new files.");
    return 1;
}
