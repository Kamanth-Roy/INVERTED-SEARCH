#include "inverted.h"

/* Display a word and each file containing it. */
static void print_word(MainNode *node)
{
    printf("Word %s is present in %zu file/s\n",
           node->word, node->file_count);

    for (SubNode *sub = node->sub_link; sub != NULL; sub = sub->next)
        printf("In file: %s %zu time/s\n", sub->filename, sub->word_count);
}

/* A single-word search uses just hash_index() and linked-list traversal.
   Multiple words also produce a ranking by distinct matched terms. */
void search_database(MainNode *table[], FileNode *head, char *query)
{
    if (database_empty(table))
    {
        puts("Database is empty. Create or load it first.");
        return;
    }

    char *words[INPUT_LEN / 2 + 1];
    int terms = 0;
    char *word = strtok(query, " \t\r\n\v\f");

    while (word != NULL)
    {
        if (strlen(word) >= LEN)
        {
            printf("Search words must be at most %d bytes.\n", LEN - 1);
            return;
        }

        normalize_word(word);

        /* Ignore repeated terms, including different capitalizations. */
        int duplicate = 0;
        for (int i = 0; i < terms; i++)
            if (strcmp(words[i], word) == 0)
                duplicate = 1;

        if (!duplicate)
            words[terms++] = word;

        word = strtok(NULL, " \t\r\n\v\f");
    }

    if (terms == 0)
    {
        puts("Enter at least one word.");
        return;
    }

    /* Find all query words using their hash buckets. */
    MainNode *matches[INPUT_LEN / 2 + 1];
    for (int i = 0; i < terms; i++)
    {
        matches[i] = find_word(table, words[i]);
        if (matches[i] != NULL)
            print_word(matches[i]);
        else
            printf("Word %s not found\n", words[i]);
    }

    if (terms == 1)
        return;

    /* Optional ranking: one score per file, without changing the index. */
    size_t file_count = 0;
    for (FileNode *file = head; file != NULL; file = file->next)
        file_count++;

    int *scores = allocate(file_count * sizeof(int));
    size_t f = 0;

    for (FileNode *file = head; file != NULL; file = file->next, f++)
    {
        for (int i = 0; i < terms; i++)
        {
            if (matches[i] == NULL)
                continue;

            for (SubNode *sub = matches[i]->sub_link; sub != NULL; sub = sub->next)
            {
                if (strcmp(file->filename, sub->filename) == 0)
                {
                    scores[f]++;
                    break;
                }
            }
        }
    }

    puts("\nRanked files (distinct query terms matched):");
    int found = 0;
    for (int score = terms; score > 0; score--)
    {
        f = 0;
        for (FileNode *file = head; file != NULL; file = file->next, f++)
        {
            if (scores[f] == score)
            {
                printf("%s: %d/%d matches\n", file->filename, score, terms);
                found = 1;
            }
        }
    }

    if (!found)
        puts("No matching files.");

    free(scores);
}
