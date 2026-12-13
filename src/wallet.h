/* wallet.h - data types and functions of the Wallet database */
#ifndef WALLET_H
#define WALLET_H

#include <stdio.h>

#define DB_FILE "wallet.txt"    /* the fixed name of the database file */
#define LINE_SIZE 64            /* input buffer, longer than any valid answer */
#define MAX_NAME 20             /* longest category name */
#define MAX_AMOUNT 999999999    /* biggest amount of one entry in HUF */

typedef struct {
    int year;
    int month;
    int day;
} Date;

/* The two values are the letters used on the screen and in the file. */
typedef enum {
    TYPE_INCOME = 'I',
    TYPE_EXPENSE = 'E'
} EntryType;

typedef struct {
    Date date;
    EntryType type;
    int cat_id;                 /* category number, counted from 1 */
    int amount;                 /* whole forints, 1 to MAX_AMOUNT */
} Entry;

/* The whole database. Both arrays are dynamic and grow with realloc. */
typedef struct {
    char **categories;          /* every name has a block of its exact length */
    int num_categories;
    Entry *entries;             /* one element for every stored entry */
    int num_entries;
    char *file_path;            /* wallet.txt in the folder of the program */
} WalletDB;

/* memory */
void free_db(WalletDB *db);
void exit_with_error(WalletDB *db, const char *message, int code);
void add_category(WalletDB *db, const char *name);
void add_entry(WalletDB *db, Entry entry);

/* reading and checking text */
int read_line(FILE *fp, char *line);
void read_input(WalletDB *db, char *line);
int parse_number(const char *text, int min, int max, int *number);
int parse_date(const char *text, Date *date);
int valid_name(const char *name);
int category_exists(const WalletDB *db, const char *name);
int parse_entry(char *line, int num_categories, Entry *entry);

/* the wallet.txt file */
void set_file_path(WalletDB *db, const char *program_path);
void load_db(WalletDB *db);
void save_db(const WalletDB *db);

#endif
