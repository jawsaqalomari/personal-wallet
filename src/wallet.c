/* wallet.c - the database of Wallet: dynamic memory, checks of typed and
   stored texts, loading and saving of wallet.txt */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "wallet.h"

/* Frees every block of the database: first each name, then the two arrays. */
void free_db(WalletDB *db)
{
    int i;

    for (i = 0; i < db->num_categories; ++i) {
        free(db->categories[i]);
    }
    free(db->categories);               /* the array of pointers itself */
    free(db->entries);
    free(db->file_path);
    db->categories = NULL;              /* freed memory must not be used again */
    db->entries = NULL;
    db->file_path = NULL;
    db->num_categories = 0;
    db->num_entries = 0;
}

/* Prints a message, frees all memory and stops the program with an exit code. */
void exit_with_error(WalletDB *db, const char *message, int code)
{
    printf("%s\n", message);
    free_db(db);
    exit(code);
}

/* Adds a category to the end of the list. The pointer array grows by one
   place and the name is copied into a block of exactly strlen + 1 characters. */
void add_category(WalletDB *db, const char *name)
{
    char **bigger = (char **)realloc(db->categories, (db->num_categories + 1) * sizeof(char *));
    char *copy = (char *)malloc((strlen(name) + 1) * sizeof(char));

    if (bigger != NULL) {
        db->categories = bigger;        /* realloc may have moved the array */
    }
    if (bigger == NULL || copy == NULL) {
        free(copy);                     /* in case only gthe array failed */
        exit_with_error(db, "Out of memory.", 2);
    } else {
        strcpy(copy, name);
        db->categories[db->num_categories] = copy;
        ++db->num_categories;
    }
}

/* Adds an entry to the end of the entry array, which grows by one element. */
void add_entry(WalletDB *db, Entry entry)
{
    Entry *bigger = (Entry *)realloc(db->entries, (db->num_entries + 1) * sizeof(Entry));

    if (bigger == NULL) {
        exit_with_error(db, "Out of memory.", 2);
    } else {
        db->entries = bigger;
        db->entries[db->num_entries] = entry;
        ++db->num_entries;
    }
}

/* Reads one line from fp (the keyboard or the file) into line, without the
   '\n'. Characters that do not fit are read and dropped, so a long line never
   spills into the next question; the cut text is longer than any valid answer,
   so every check refuses it. Returns 1 if a line was read, 0 at end of input. */
int read_line(FILE *fp, char *line)
{
    char c = '\0';
    int length = 0;

    while (fscanf(fp, "%c", &c) == 1 && c != '\n') {
        if (length < LINE_SIZE - 1) {   /* one place is kept for the '\0' */
            line[length] = c;
            ++length;
        }
    }
    line[length] = '\0';
    return (c == '\n' || length > 0);   /* a last line without '\n' counts too */
}

/* Reads the user's answer. If the input was closed (Ctrl+D on Linux, Ctrl+Z
   on Windows) the program frees its memory and exits with code 1. */
void read_input(WalletDB *db, char *line)
{
    if (!read_line(stdin, line)) {
        exit_with_error(db, "Input closed.", 1);
    }
}

/* Turns a text of 1 to 9 digits into a number (signs, spaces and letters are
   refused). Returns 1 if the number lies between min and max; the value in
   *number may be used only in that case. */
int parse_number(const char *text, int min, int max, int *number)
{
    int length = (int)strlen(text);
    int valid = (length >= 1 && length <= 9);   /* 9 digits always fit in an int */
    int value = 0;
    int i;

    for (i = 0; i < length && valid; ++i) {
        if (text[i] >= '0' && text[i] <= '9') {
            value = value * 10 + (text[i] - '0');
        } else {
            valid = 0;
        }
    }
    *number = value;
    return (valid && value >= min && value <= max);
}

/* Checks that the text is a real calendar date written as YYYY-MM-DD with a
   year from 1900 to 2100 and stores it in *date. Returns 1 if it is valid. */
int parse_date(const char *text, Date *date)
{
    int month_days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int valid = (strlen(text) == 10);
    int i;

    for (i = 0; i < 10 && valid; ++i) {
        if (i == 4 || i == 7) {         /* the places of the two '-' signs */
            valid = (text[i] == '-');
        } else {
            valid = (text[i] >= '0' && text[i] <= '9');
        }
    }
    if (valid) {
        date->year = (text[0] - '0') * 1000 + (text[1] - '0') * 100
                     + (text[2] - '0') * 10 + (text[3] - '0');
        date->month = (text[5] - '0') * 10 + (text[6] - '0');
        date->day = (text[8] - '0') * 10 + (text[9] - '0');
        if (date->year % 4 == 0 && (date->year % 100 != 0 || date->year % 400 == 0)) {
            month_days[1] = 29;         /* February of a leap year */
        }
        valid = (date->year >= 1900 && date->year <= 2100
                 && date->month >= 1 && date->month <= 12
                 && date->day >= 1 && date->day <= month_days[date->month - 1]);
    }
    return valid;
}

/* A valid category name has 1 to 20 characters: letters, digits, underscores. */
int valid_name(const char *name)
{
    int length = (int)strlen(name);
    int valid = (length >= 1 && length <= MAX_NAME);
    int i;
    char c;

    for (i = 0; i < length && valid; ++i) {
        c = name[i];
        valid = ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')
                 || (c >= '0' && c <= '9') || c == '_');
    }
    return valid;
}

/* Returns 1 if a category with exactly this name (case-sensitive) exists. */
int category_exists(const WalletDB *db, const char *name)
{
    int found = 0;
    int i;

    for (i = 0; i < db->num_categories && !found; ++i) {
        found = (strcmp(db->categories[i], name) == 0);
    }
    return found;
}

/* Checks one entry line of the file: "YYYY-MM-DD T amount category". The date
   and the type have fixed places and the amount ends at the next space. The
   three spaces are replaced by '\0', which cuts the line into four texts. */
int parse_entry(char *line, int num_categories, Entry *entry)
{
    int length = (int)strlen(line);
    int cut = 13;                       /* the amount starts at position 13 */
    int valid = 0;

    while (cut < length && line[cut] != ' ') {
        ++cut;                          /* look for the space after the amount */
    }
    if (cut < length && line[10] == ' ' && line[12] == ' ') {
        line[10] = '\0';                /* end of the date */
        line[12] = '\0';                /* end of the type letter */
        line[cut] = '\0';               /* end of the amount */
        entry->type = (EntryType)line[11];
        valid = (parse_date(line, &entry->date)
                 && (entry->type == TYPE_INCOME || entry->type == TYPE_EXPENSE)
                 && parse_number(&line[13], 1, MAX_AMOUNT, &entry->amount)
                 && parse_number(&line[cut + 1], 1, num_categories, &entry->cat_id));
    }
    return valid;
}

/* Builds the path of wallet.txt from the path of the program (argv[0]), so the
   same file is used from any working directory. The folder part ends at the
   last slash or backslash; without one the current folder is used. */
void set_file_path(WalletDB *db, const char *program_path)
{
    int folder_length = 0;
    int i;

    for (i = 0; program_path[i] != '\0'; ++i) {
        if (program_path[i] == '/' || program_path[i] == '\\') {
            folder_length = i + 1;      /* keep the slash itself */
        }
    }
    db->file_path = (char *)malloc((folder_length + strlen(DB_FILE) + 1) * sizeof(char));
    if (db->file_path == NULL) {
        exit_with_error(db, "Not enough memory.", 1);
    }
    for (i = 0; i < folder_length; ++i) {
        db->file_path[i] = program_path[i];
    }
    strcpy(db->file_path + folder_length, DB_FILE);
}

/* Fills the database at startup. Without a file the six predefined categories
   are created. An existing file is read line by line with the same checks as
   the keyboard input, and any wrong line stops the program. */
void load_db(WalletDB *db)
{
    FILE *fp = fopen(db->file_path, "r");
    char line[LINE_SIZE];
    Entry entry;
    int count = 0;                      /* the number promised by a count line */
    int ok;
    int i;

    if (fp == NULL) {
        printf("No database found in wallet.txt. Starting with an empty one.\n");
        add_category(db, "Home");
        add_category(db, "Food");
        add_category(db, "Travel");
        add_category(db, "Party");
        add_category(db, "Scholarship");
        add_category(db, "Salary");
    } else {
        ok = (read_line(fp, line) && parse_number(line, 1, INT_MAX, &count));
        for (i = 0; i < count && ok; ++i) {
            ok = (read_line(fp, line) && valid_name(line) && !category_exists(db, line));
            if (ok) {
                add_category(db, line);
            }
        }
        ok = (ok && read_line(fp, line) && parse_number(line, 0, INT_MAX, &count));
        for (i = 0; i < count && ok; ++i) {
            ok = (read_line(fp, line) && parse_entry(line, db->num_categories, &entry));
            if (ok) {
                add_entry(db, entry);
            }
        }
        if (read_line(fp, line)) {
            ok = 0;                     /* more lines than the counts promise */
        }
        fclose(fp);
        if (!ok) {
            exit_with_error(db, "Cannot read wallet.txt.", 1);
        }
        printf("Loaded %d categories and %d entries from wallet.txt.\n",
               db->num_categories, db->num_entries);
    }
}

/* Rewrites the whole wallet.txt from the memory. If the file cannot be opened,
   written or closed, only a message is printed and the data stays in memory. */
void save_db(const WalletDB *db)
{
    FILE *fp = fopen(db->file_path, "w");
    Entry entry;
    int saved = 0;
    int i;

    if (fp != NULL) {
        saved = (fprintf(fp, "%d\n", db->num_categories) > 0);
        for (i = 0; i < db->num_categories && saved; ++i) {
            saved = (fprintf(fp, "%s\n", db->categories[i]) > 0);
        }
        if (saved) {
            saved = (fprintf(fp, "%d\n", db->num_entries) > 0);
        }
        for (i = 0; i < db->num_entries && saved; ++i) {
            entry = db->entries[i];
            saved = (fprintf(fp, "%04d-%02d-%02d %c %d %d\n", entry.date.year, entry.date.month,
                             entry.date.day, (char)entry.type, entry.amount, entry.cat_id) > 0);
        }
        if (fclose(fp) != 0) {          /* closing writes out the last data */
            saved = 0;
        }
    }
    if (!saved) {
        printf("Cannot save wallet.txt.\n");
    }
}
