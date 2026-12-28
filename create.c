#include "inverted.h"
#include <sys/stat.h>
#include <stdint.h>

/* Normalize during both creation and search. */
void normalize_word(char *word)
{
    for (int i = 0; word[i] != '\0'; i++)
        word[i] = (char)tolower((unsigned char)word[i]);
}

/* A-Z and a-z use buckets 0-25; everything else uses bucket 26. */
int hash_index(const char *word)
{
    int ch = tolower((unsigned char)word[0]);

    if (ch >= 'a' && ch <= 'z')
        return ch - 'a';

    return 26;
}

/* Find one word in its bucket. */
MainNode *find_word(MainNode *table[], const char *word)
{
    MainNode *node = table[hash_index(word)];

    while (node != NULL)
    {
        if (strcmp(node->word, word) == 0)
            return node;
        node = node->main_link;
    }
    return NULL;
}

/* The core of the project: insert a word or update its counts.
   The caller supplies a normalized, validated word and filename. */
int store_word(MainNode *table[], const char *word,
                       const char *filename, size_t count)
{
    int index = hash_index(word);
    MainNode *main_node = table[index];
    MainNode *last_main = NULL;

    /* Find the word in the linked list at this index. */
    while (main_node != NULL && strcmp(main_node->word, word) != 0)
    {
        last_main = main_node;
        main_node = main_node->main_link;
    }

    /* Case 1: word is not present. Create a main node. */
    if (main_node == NULL)
    {
        main_node = allocate(sizeof(MainNode));
        strcpy(main_node->word, word);

        if (last_main == NULL)
            table[index] = main_node;
        else
            last_main->main_link = main_node;
    }

    SubNode *sub_node = main_node->sub_link;
    SubNode *last_sub = NULL;

    while (sub_node != NULL)
    {
        /* Case 2: same word in the same file. Increase its count. */
        if (strcmp(sub_node->filename, filename) == 0)
        {
            if (count > SIZE_MAX - sub_node->word_count)
                return 0;
            sub_node->word_count += count;
            return 1;
        }

        last_sub = sub_node;
        sub_node = sub_node->next;
    }

    /* Case 3: a new file for this word. Create a sub node. */
    sub_node = allocate(sizeof(SubNode));
    strcpy(sub_node->filename, filename);
    sub_node->word_count = count;

    if (last_sub == NULL)
        main_node->sub_link = sub_node;
    else
        last_sub->next = sub_node;

    main_node->file_count++;
    return 1;
}

/* Read one complete whitespace-separated word.
   Return 1 = word, 0 = end, -1 = too long, -2 = invalid text. */
static int read_word(FILE *fp, char word[LEN])
{
    int ch;
    int length = 0;
    int too_long = 0;

    do
    {
        ch = fgetc(fp);
    } while (ch != EOF && isspace((unsigned char)ch));

    if (ch == EOF)
        return 0;

    while (ch != EOF && !isspace((unsigned char)ch))
    {
        if (ch == 0)
            return -2;

        if (length < LEN - 1)
            word[length++] = (char)ch;
        else
            too_long = 1;

        ch = fgetc(fp);
    }

    word[length] = '\0';

    if (too_long)
        return -1;
    return 1;
}

/* Stage a file's words first, so failed reads cannot corrupt the database. */
static int index_file(MainNode *table[], FileNode *file)
{
    struct stat info;
    if (stat(file->filename, &info) != 0 || !S_ISREG(info.st_mode))
    {
        printf("Cannot read input file: %s\n", file->filename);
        return 0;
    }

    FILE *fp = fopen(file->filename, "r");
    if (fp == NULL)
    {
        perror(file->filename);
        return 0;
    }

    MainNode *pending[SIZE] = {NULL};
    char word[LEN];
    int status;
    int skipped = 0;
    int overflow = 0;

    while ((status = read_word(fp, word)) != 0)
    {
        if (status == -2)
            break;
        if (status == -1)
        {
            skipped = 1;
            continue;
        }
        normalize_word(word);
        if (!store_word(pending, word, file->filename, 1))
        {
            overflow = 1;
            break;
        }
    }

    int failed = ferror(fp) || status == -2 || overflow;
    if (fclose(fp) != 0)
        failed = 1;

    if (failed || database_empty(pending))
    {
        printf("No index created for %s: %s\n", file->filename,
               failed ? "invalid or unreadable text" : "no valid words");
        free_table(pending);
        return 0;
    }

    /* A successful read: transfer the counts to the real database. */
    for (int i = 0; i < SIZE; i++)
    {
        MainNode *main_node = pending[i];

        while (main_node != NULL)
        {
            store_word(table, main_node->word, file->filename,
                       main_node->sub_link->word_count);
            main_node = main_node->main_link;
        }
    }

    free_table(pending);
    file->indexed = 1;

    if (skipped)
        printf("Warning: skipped words longer than %d bytes in %s\n",
               LEN - 1, file->filename);

    printf("Database created for: %s\n", file->filename);
    return 1;
}

int create_database(MainNode *table[], FileNode *head)
{
    int pending = 0;
    int changed = 0;

    if (head == NULL)
    {
        puts("No input files. Add a text file using option 4.");
        return 0;
    }

    while (head != NULL)
    {
        if (!head->indexed)
        {
            pending = 1;
            if (index_file(table, head))
                changed = 1;
        }
        head = head->next;
    }

    if (!pending)
        puts("Database already created. Use Update to add new files.");
    return changed;
}

int update_database(MainNode *table[], FileNode **head, const char *filename)
{
    if (!add_file(head, filename))
        return 0;

    /* Only index the new file. Keep existing counts unchanged. */
    FileNode *last = *head;
    FileNode *previous = NULL;

    while (last->next != NULL)
    {
        previous = last;
        last = last->next;
    }

    if (!index_file(table, last))
    {
        /* Failed additions must not remain in the filename list. */
        if (previous == NULL)
            *head = NULL;
        else
            previous->next = NULL;

        free(last);
        return 0;
    }
    return 1;
}
