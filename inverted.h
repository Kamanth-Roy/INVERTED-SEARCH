#ifndef INVERTED_H
#define INVERTED_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define SIZE 27
#define LEN 256
#define INPUT_LEN 1024
#define BACKUP_NAME "index.txt"

/* List of input files. The indexed flag prevents duplicate counting. */
typedef struct FileNode
{
    char filename[LEN];
    int indexed;
    struct FileNode *next;
} FileNode;

/* A file containing a particular word. */
typedef struct SubNode
{
    char filename[LEN];
    size_t word_count;
    struct SubNode *next;
} SubNode;

/* A unique word in a hash bucket. */
typedef struct MainNode
{
    char word[LEN];
    size_t file_count;
    SubNode *sub_link;
    struct MainNode *main_link;
} MainNode;

/* File validation and memory management */
int valid_filename(const char *filename);
int same_file(const char *first, const char *second);
FileNode *find_file(FileNode *head, const char *filename);
FileNode *append_file(FileNode **head, const char *filename, int indexed);
int add_file(FileNode **head, const char *filename);
int database_empty(MainNode *table[]);
void *allocate(size_t size);
void free_table(MainNode *table[]);
void free_files(FileNode *head);

/* Indexing and searching */
void normalize_word(char *word);
int hash_index(const char *word);
MainNode *find_word(MainNode *table[], const char *word);
int store_word(MainNode *table[], const char *word,
               const char *filename, size_t count);
int create_database(MainNode *table[], FileNode *head);
int update_database(MainNode *table[], FileNode **head, const char *filename);
void display_database(MainNode *table[]);
void search_database(MainNode *table[], FileNode *head, char *query);

/* Persistence: return 1 on success, 0 on failure. */
int save_database(MainNode *table[], FileNode *head, const char *filename);
int load_database(MainNode *table[], FileNode **head, const char *filename);

#endif
