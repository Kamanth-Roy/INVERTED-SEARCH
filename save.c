#define _POSIX_C_SOURCE 200809L
#include "inverted.h"
#include <sys/stat.h>
#include <unistd.h>

/* Escape the backup separator and the escape character itself. */
static void write_field(FILE *fp, const char *text)
{
    while (*text != '\0')
    {
        if (*text == ';')
            fputs("%3B", fp);
        else if (*text == '%')
            fputs("%25", fp);
        else
            fputc((unsigned char)*text, fp);
        text++;
    }
}

/* One line per unique word. Header and END identify complete backups. */
static void write_database(FILE *fp, MainNode *table[])
{
    fputs("INVERTED_INDEX_V1\n", fp);

    for (int i = 0; i < SIZE; i++)
    {
        for (MainNode *node = table[i]; node != NULL; node = node->main_link)
        {
            fprintf(fp, "#%d;", i);
            write_field(fp, node->word);
            fprintf(fp, ";%zu;", node->file_count);

            for (SubNode *sub = node->sub_link; sub != NULL; sub = sub->next)
            {
                write_field(fp, sub->filename);
                fprintf(fp, ";%zu;", sub->word_count);
            }
            fputc('\n', fp);
        }
    }

    fputs("END\n", fp);
}

int save_database(MainNode *table[], FileNode *head, const char *filename)
{
    if (database_empty(table))
    {
        puts("Database is empty. Nothing to save.");
        return 0;
    }

    if (filename[0] == '\0' || strlen(filename) >= LEN ||
        strpbrk(filename, "\r\n") != NULL)
    {
        puts("Invalid backup filename.");
        return 0;
    }

    if (find_file(head, filename) != NULL)
    {
        puts("Cannot overwrite an input file.");
        return 0;
    }

    struct stat info;
    if (lstat(filename, &info) == 0 && !S_ISREG(info.st_mode))
    {
        puts("Backup destination must be a regular file, not a link or directory.");
        return 0;
    }

    /* Write a temporary file, then replace the destination on success.
       This preserves the previous backup if writing fails. */
    char temp_name[LEN + 16];
    snprintf(temp_name, sizeof(temp_name), "%s.tmp.XXXXXX", filename);

    int fd = mkstemp(temp_name);
    if (fd < 0)
    {
        perror("Cannot create backup");
        return 0;
    }

    FILE *fp = fdopen(fd, "w");
    if (fp == NULL)
    {
        perror("Cannot open backup");
        close(fd);
        remove(temp_name);
        return 0;
    }

    write_database(fp, table);

    int failed = ferror(fp);
    if (fclose(fp) != 0)
        failed = 1;

    if (failed || rename(temp_name, filename) != 0)
    {
        puts("Backup failed. Existing backup was not replaced.");
        remove(temp_name);
        return 0;
    }

    printf("Database saved successfully in %s\n", filename);
    return 1;
}
