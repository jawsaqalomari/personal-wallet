/* main.c - the main menu of Wallet and its four menu options */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "wallet.h"

/* Returns today's date from the system clock. */
Date today(void)
{
    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    Date date = {1900, 1, 1};           /* stays only if the clock cannot be read */

    if (local != NULL) {
        date.year = local->tm_year + 1900;      /* tm_year counts from 1900 */
        date.month = local->tm_mon + 1;         /* tm_mon counts from 0 */
        date.day = local->tm_mday;
    }
    return date;
}

/* Turns a date into one number such as 20261031, so dates can be compared. */
int date_to_number(Date date)
{
    return date.year * 10000 + date.month * 100 + date.day;
}

/* Repeats the question until a valid date is typed. Returns 1 if a date was
   given, or 0 if the user only pressed Enter (accepted when allow_empty is 1). */
int ask_date(WalletDB *db, const char *question, int allow_empty, Date *date)
{
    char line[LINE_SIZE];
    int given = 0;
    int done = 0;

    while (!done) {
        printf("%s", question);
        read_input(db, line);
        if (parse_date(line, date)) {
            given = 1;
            done = 1;
        } else if (allow_empty && line[0] == '\0') {
            done = 1;                   /* only Enter was pressed */
        } else {
            printf("Invalid date. Use the format YYYY-MM-DD, such as 2026-10-31.\n");
        }
    }
    return given;
}

/* Menu option 1: asks for the date, type, category and amount of an entry,
   then stores and saves it if the user confirms. */
void menu_add_entry(WalletDB *db)
{
    char line[LINE_SIZE];
    Entry entry;
    int valid;
    int i;

    if (!ask_date(db, "Date (YYYY-MM-DD, press Enter for today): ", 1, &entry.date)) {
        entry.date = today();
        printf("%04d-%02d-%02d\n", entry.date.year, entry.date.month, entry.date.day);
    }
    do {
        printf("Type (I = Income, E = Expenses): ");
        read_input(db, line);
        valid = (strcmp(line, "I") == 0 || strcmp(line, "E") == 0);
        if (!valid) {
            printf("Invalid type. Enter the letter I or E.\n");
        }
    } while (!valid);
    entry.type = (EntryType)line[0];    /* the letter is the value of the enum */

    for (i = 0; i < db->num_categories; ++i) {
        printf("%d) %s\n", i + 1, db->categories[i]);
    }
    do {
        printf("Category number: ");
        read_input(db, line);
        valid = parse_number(line, 1, db->num_categories, &entry.cat_id);
        if (!valid) {
            printf("There is no such category. Choose a number from 1 to %d.\n",
                   db->num_categories);
        }
    } while (!valid);

    do {
        printf("Amount (HUF): ");
        read_input(db, line);
        valid = parse_number(line, 1, MAX_AMOUNT, &entry.amount);
        if (!valid) {
            printf("Please enter a whole number from 1 to %d.\n", MAX_AMOUNT);
        }
    } while (!valid);

    do {
        printf("Add entry: %04d-%02d-%02d %c, %s, %d HUF? (y/n): ",
               entry.date.year, entry.date.month, entry.date.day, (char)entry.type,
               db->categories[entry.cat_id - 1], entry.amount);
        read_input(db, line);
    } while (strcmp(line, "y") != 0 && strcmp(line, "n") != 0);

    if (line[0] == 'y') {
        add_entry(db, entry);
        save_db(db);
        printf("Added entry.\n");
    } else {
        printf("Discarded entry.\n");
    }
}

/* Menu option 2: asks for a new category name until it is valid and not used
   yet, or until the user cancels with an empty line. */
void menu_create_category(WalletDB *db)
{
    char line[LINE_SIZE];
    int done = 0;

    while (!done) {
        printf("New category name (press Enter to cancel): ");
        read_input(db, line);
        if (line[0] == '\0') {
            done = 1;                   /* empty line: back to the menu */
        } else if (!valid_name(line)) {
            printf("Invalid name. Names must be 1 to 20 characters: "
                   "letters, digits and underscores.\n");
        } else if (category_exists(db, line)) {
            printf("The \"%s\" category already exists.\n", line);
        } else {
            add_category(db, line);
            save_db(db);
            printf("Created category \"%s\".\n", line); 
            done = 1;
        }
    }
}

/* Menu option 3: totals of all entries and the category with the highest
   expenses. The expenses array has one sum per category. */
void menu_summary(WalletDB *db)
{
    long long *expenses = (long long *)calloc(db->num_categories, sizeof(long long));
    long long total_income = 0;
    long long total_expenses = 0;
    Entry entry;
    int top = 0;                        /* index of the most expensive category */
    int i;

    if (expenses == NULL) {
        exit_with_error(db, "Out of memory.", 2);
    } else {
        for (i = 0; i < db->num_entries; ++i) {
            entry = db->entries[i];
            if (entry.type == TYPE_INCOME) {
                total_income += entry.amount;
            } else {
                total_expenses += entry.amount;
                expenses[entry.cat_id - 1] += entry.amount;     /* index = number - 1 */
            }
        }
        for (i = 1; i < db->num_categories; ++i) {
            if (expenses[i] > expenses[top]) {
                top = i;                /* on equal sums the earlier category stays */  
            }
        }
        printf("Total income: %lld HUF\n", total_income);
        printf("Total expenses: %lld HUF\n", total_expenses);
        printf("Balance: %lld HUF\n", total_income - total_expenses);
        if (total_expenses > 0) {
            printf("Most expensive category: %s (%lld HUF)\n", db->categories[top], expenses[top]);
        } else {
            printf("Most expensive category: none (no expenses yet)\n");
        }
        free(expenses);
        expenses = NULL;
    }
}

/* Adds up the entries between two dates (both included) for every category
   and prints the table. Each array has one element per category. The largest
   array is not in the table of the specification: it holds the largest single
   expense of each category and can be printed as one more %12lld column. */
void print_period(WalletDB *db, Date start, Date end)
{
    long long *income = (long long *)calloc(db->num_categories, sizeof(long long));
    long long *expenses = (long long *)calloc(db->num_categories, sizeof(long long));
    long long *largest = (long long *)calloc(db->num_categories, sizeof(long long));
    long long total_income = 0;
    long long total_expenses = 0;
    Entry entry;
    int first_day = date_to_number(start);
    int last_day = date_to_number(end);
    int count = 0;                      /* entries inside the period */
    int cat_index;
    int i;

    if (income == NULL || expenses == NULL || largest == NULL) {
        free(income);                   /* free(NULL) does nothing */
        free(expenses);
        free(largest);
        exit_with_error(db, "Out of memory.", 2);
    } else {
        for (i = 0; i < db->num_entries; ++i) {
            entry = db->entries[i];
            cat_index = entry.cat_id - 1;
            if (date_to_number(entry.date) >= first_day && date_to_number(entry.date) <= last_day) {
                ++count;
                if (entry.type == TYPE_INCOME) {
                    income[cat_index] += entry.amount;
                    total_income += entry.amount;
                } else {
                    expenses[cat_index] += entry.amount;
                    total_expenses += entry.amount;
                    if (entry.amount > largest[cat_index]) {
                        largest[cat_index] = entry.amount;
                    }
                }
            }
        }
        if (count == 0) {
            printf("No entries between %04d-%02d-%02d and %04d-%02d-%02d.\n",
                   start.year, start.month, start.day, end.year, end.month, end.day);
        } else {
            printf("Period: from %04d-%02d-%02d to %04d-%02d-%02d (%d records)\n",
                   start.year, start.month, start.day, end.year, end.month, end.day, count);
            printf("%-20s%12s%12s\n", "Category", "Income", "Expenses");
            for (i = 0; i < db->num_categories; ++i) {
                printf("%-20s%12lld%12lld\n", db->categories[i], income[i], expenses[i]);
            }
            printf("%-20s%12lld%12lld\n", "All", total_income, total_expenses);
        }
        free(income);
        free(expenses);
        free(largest);
        income = NULL;
        expenses = NULL;
        largest = NULL;
    }
}

/* Menu option 4: asks for the first and the last day of a period (an empty
   start date cancels) and shows the statistics of that period. */
void menu_statistics(WalletDB *db)
{
    Date start;
    Date end;
    int valid;

    if (ask_date(db, "Start Date (YYYY-MM-DD, press Enter to cancel): ", 1, &start)) {
        do {
            ask_date(db, "End Date (YYYY-MM-DD): ", 0, &end);
            valid = (date_to_number(end) >= date_to_number(start));
            if (!valid) {
                printf("End date cannot be earlier than start date.\n");
            }
        } while (!valid);
        print_period(db, start, end);
    }
}

int main(int argc, char *argv[])
{
    WalletDB db = {NULL, 0, NULL, 0, NULL};     /* empty database, nothing allocated yet */
    char line[LINE_SIZE];
    int choice = 0;

    if (argc > 0) {
        set_file_path(&db, argv[0]);
    } else {
        set_file_path(&db, "");         /* no program name: use the current folder */
    }
    load_db(&db);
    while (choice != 5) {               /* 5 is the Exit option */
        printf("\n=== WALLET ===\n");
        printf("1) Add income or expenses\n");
        printf("2) Create a category\n");
        printf("3) Summary\n");
        printf("4) Statistics for a period\n");
        printf("5) Exit\n");
        printf("Select [1-5]: ");
        read_input(&db, line);
        if (!parse_number(line, 1, 5, &choice)) {
            choice = 0;                 /* not a valid option */
        }
        switch (choice) {
            case 1: menu_add_entry(&db); break;
            case 2: menu_create_category(&db); break;
            case 3: menu_summary(&db); break;
            case 4: menu_statistics(&db); break;
            case 5: printf("Goodbye.\n"); break;
            default: printf("Invalid option. Enter a number from 1 to 5.\n"); break;
        }
    }
    free_db(&db);                       /* normal exit: all memory is given back */
    return 0;
}
