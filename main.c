#include "inverted.h"

/* Read an entire line so invalid/long input never affects the next prompt.
   Return 0 on end of input. */
static int read_input(const char *prompt, char input[INPUT_LEN])
{
    while (1)
    {
        printf("%s", prompt);
        fflush(stdout);

        int ch;
        size_t length = 0;
        int invalid = 0;

        while ((ch = getchar()) != '\n' && ch != EOF)
        {
            if (ch == 0 || length >= INPUT_LEN - 1)
                invalid = 1;
            else
                input[length++] = (char)ch;
        }

        if (ch == EOF && length == 0 && !invalid)
            return 0;

        if (invalid)
        {
            puts("Invalid or too long input. Please try again.");
            if (ch == EOF)
                return 0;
            continue;
        }

        input[length] = '\0';

        /* Trim outer whitespace; preserve spaces inside filenames. */
        char *start = input;
        while (isspace((unsigned char)*start))
            start++;

        size_t len = strlen(start);
        while (len > 0 && isspace((unsigned char)start[len - 1]))
            len--;

        memmove(input, start, len);
        input[len] = '\0';
        return 1;
    }
}

static int confirm(const char *prompt)
{
    char input[INPUT_LEN];
    while (read_input(prompt, input))
    {
        if (strcmp(input, "y") == 0 || strcmp(input, "Y") == 0)
            return 1;
        if (strcmp(input, "n") == 0 || strcmp(input, "N") == 0 ||
            input[0] == '\0')
            return 0;

        puts("Enter y or n.");
    }
    return 0;
}

static int save_prompt(MainNode *table[], FileNode *head)
{
    char name[INPUT_LEN];

    if (database_empty(table))
    {
        puts("Database is empty. Nothing to save.");
        return 0;
    }

    if (!read_input("Enter backup filename [index.txt]: ", name))
        return 0;

    return save_database(table, head,
                         name[0] == '\0' ? BACKUP_NAME : name);
}

static void print_menu(void)
{
    puts("\n----- INVERTED SEARCH -----");
    puts("1. Create Database");
    puts("2. Display Database");
    puts("3. Search Database");
    puts("4. Update Database (add file)");
    puts("5. Save Database");
    puts("6. Load Database");
    puts("7. Exit");
}

int main(int argc, char *argv[])
{
    MainNode *table[SIZE] = {NULL};
    FileNode *head = NULL;
    char input[INPUT_LEN];
    int dirty = 0;

    for (int i = 1; i < argc; i++)
        add_file(&head, argv[i]);

    /* Starting without documents is useful for restoring a backup. */
   if (argc < 2)
{
    printf("Invalid arguments!\n");
    printf("Usage: %s file1.txt [file2.txt ...]\n", argv[0]);
    return EXIT_FAILURE;
}

    while (1)
    {
        print_menu();
        if (!read_input("Enter your choice: ", input))
            break;

        if (strlen(input) != 1 || input[0] < '1' || input[0] > '7')
        {
            puts("Invalid choice. Enter a number from 1 to 7.");
            continue;
        }

        switch (input[0] - '0')
        {
            case 1:
                if (create_database(table, head))
                    dirty = 1;
                break;

            case 2:
                display_database(table);
                break;

            case 3:
                if (database_empty(table))
                {
                    puts("Database is empty. Create or load it first.");
                    break;
                }
                if (!read_input("Enter word(s) to search: ", input))
                    goto cleanup;
                search_database(table, head, input);
                break;

            case 4:
                if (!read_input("Enter new text filename: ", input))
                    goto cleanup;
                if (update_database(table, &head, input))
                    dirty = 1;
                break;

            case 5:
                if (save_prompt(table, head))
                    dirty = 0;
                break;

            case 6:
                if (!read_input("Enter backup filename [index.txt]: ", input))
                    goto cleanup;
                if (dirty &&
                    !confirm("Replace database and discard unsaved changes? (y/n): "))
                {
                    puts("Load cancelled.");
                    break;
                }
                if (load_database(table, &head,
                                  input[0] == '\0' ? BACKUP_NAME : input))
                    dirty = 0;
                break;

            case 7:
                /* Never silently overwrite an existing backup at exit. */
                if (dirty && confirm("Save changes before exiting? (y/n): "))
                {
                    if (!save_prompt(table, head))
                    {
                        puts("Save failed or cancelled. Returning to menu.");
                        break;
                    }
                }
                goto cleanup;
        }
    }

cleanup:
    free_table(table);
    free_files(head);
    puts("Task accomplished successfully.");
    puts("Program exited.");
    return EXIT_SUCCESS;
}
