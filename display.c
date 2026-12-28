#include "inverted.h"

void display_database(MainNode *table[])
{
    if (database_empty(table))
    {
        puts("Database is empty. Create or load it first.");
        return;
    }

    puts("\n[Index]  |   [Word]   |  File count  |  Filename |  Word count");
    puts("-----------------------------------------------------------------");

    for (int i = 0; i < SIZE; i++)
    {
        MainNode *main_node = table[i];

        while (main_node != NULL)
        {
            printf("   [%2d] : [%-10s]  :  %zu file/s :", i, main_node->word,
                   main_node->file_count);

            SubNode *sub_node = main_node->sub_link;
            while (sub_node != NULL)
            {
                printf("  %s :    %zu", sub_node->filename, sub_node->word_count);
                sub_node = sub_node->next;
            }

            printf("\n");
            main_node = main_node->main_link;
        }
    }
}
