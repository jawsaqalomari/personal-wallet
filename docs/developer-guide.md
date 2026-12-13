# Wallet – Developer Documentation

*Basics of Programming 1 · BME VIK*

## 1. Solution overview

Wallet is a C99 console program that records incomes and expenses in categories, keeps them in the text file wallet.txt and prints a summary and per-period statistics. The code is split into three files: one module for the database and one for the user interface.

| File     | What it contains                                                                                                                                         |
|----------|----------------------------------------------------------------------------------------------------------------------------------------------------------|
| wallet.h | The constants, the four data types and the prototypes of every function in wallet.c. Both .c files include it.                                           |
| wallet.c | The database module: dynamic memory (adding and freeing), reading and checking text (numbers, dates, names, entry lines), loading and saving wallet.txt. |
| main.c   | The user interface: date helpers, the four menu options and main.                                                                                        |

The program runs in four steps:

1.  main declares one local variable, WalletDB db = {NULL, 0, NULL, 0}: an empty database with nothing allocated. There are no global variables; every function gets &db.

2.  load_db fills the database from wallet.txt, or creates the six predefined categories if there is no file.

3.  The menu loop shows the menu, reads a choice from 1 to 5 and calls the matching menu\_... function until the user picks 5.

4.  free_db gives back all memory and main returns 0.

Every way out of the program on an error goes through exit_with_error, which prints the message, frees all memory and exits with the right code (see section 6).

## 2. Data structures

All data lives in one WalletDB structure that holds two dynamic arrays. Both arrays start empty (NULL, count 0) and grow by one element each time something is added.

| Type      | Fields                                                                    | Meaning                                                                                                           |
|-----------|---------------------------------------------------------------------------|-------------------------------------------------------------------------------------------------------------------|
| Date      | int year, month, day                                                      | A calendar date.                                                                                                  |
| EntryType | TYPE_INCOME = 'I', TYPE_EXPENSE = 'E'                                     | An enum whose values are the letters shown on screen and stored in the file, so no conversion is needed.          |
| Entry     | Date date, EntryType type, int cat_id, int amount                         | One income or expense. cat_id is the category number counted from 1; amount is whole forints from 1 to 999999999. |
| WalletDB  | char \*\*categories, int num_categories, Entry \*entries, int num_entries | The whole database.                                                                                               |

**The categories array** (char \*\*categories) is a dynamic 2D array of characters. It is an array of pointers, and each pointer points to a separately allocated string of exactly strlen(name) + 1 bytes. categories\[0\] is category number 1, so an entry's category name is categories\[cat_id - 1\].

**The entries array** (Entry \*entries) is a dynamic array of structures stored side by side, in the order they were added.

**Temporary arrays.** The summary and the period statistics calloc one long long per category to add up the amounts, and free them before returning. All sums are long long, because many amounts of up to 999999999 overflow an int.

**Constants** (in wallet.h):

| Constant   | Value        | Use                                                               |
|------------|--------------|-------------------------------------------------------------------|
| DB_FILE    | "wallet.txt" | Name of the database file.                                        |
| LINE_SIZE  | 64           | Size of the temporary input buffer; longer than any valid answer. |
| MAX_NAME   | 20           | Longest category name.                                            |
| MAX_AMOUNT | 999999999    | Largest amount of one entry.                                      |

The only fixed-size arrays are the temporary input buffers (char line\[LINE_SIZE\]) and the table of month lengths in parse_date. Stored data is always allocated to its exact size.

## 3. Algorithms

**Growing an array by one.** add_category and add_entry call realloc for count + 1 elements and store the result in a temporary pointer (bigger) first. If realloc fails, the old array is still valid, so it can be freed before the program exits; only on success is bigger written back into the database. realloc(NULL, ...) works like malloc, so the first element needs no special case. A new category name is copied into a block of exactly strlen(name) + 1 characters with strcpy.

**Freeing.** free_db frees each category name first, then the pointer array, then the entry array, and sets both pointers to NULL. The order matters: freeing the pointer array first would lose the addresses of the names.

**Reading a line.** read_line reads one character at a time with fscanf(fp, "%c", &c) until a newline or the end of input. It works for both the keyboard (stdin) and the file. Characters beyond 63 are read and dropped, so a long line never spills into the next question; the cut text is longer than any valid answer, so every check refuses it. A last line without a newline still counts.

**Checking a number.** parse_number accepts 1 to 9 digits and nothing else (no sign, space or letter), builds the value digit by digit (value \* 10 + digit) and checks it against a minimum and maximum. Nine digits always fit in an int, so there is no overflow.

**Checking a date.** parse_date requires exactly 10 characters with - at positions 4 and 7 and digits everywhere else. It then checks the year (1900 to 2100), the month (1 to 12) and the day against a table of month lengths, where February gets 29 days in a leap year: divisible by 4 and either not by 100 or by 400.

**Checking a category name.** valid_name accepts 1 to 20 characters, each a letter, digit or underscore, checked with ASCII comparisons. category_exists compares the name with every stored name using strcmp, so names are case-sensitive.

**Loading wallet.txt.** load_db reads the file line by line in a fixed order: the category count, that many names, the entry count, that many entry lines, and then checks that no line is left. Every line goes through the same checks as keyboard input. parse_entry cuts an entry line into four texts by writing '\0' over the three spaces (positions 10 and 12, and the space after the amount), then checks the date, the type letter, the amount and the category number. Each check sets a flag ok; the loops stop as soon as ok becomes 0, and a broken file prints Cannot read wallet.txt. and exits with code 1. The file is never changed while loading.

**Saving wallet.txt.** save_db rewrites the whole file after every change with fprintf, in the same format. The result of every fprintf and of fclose is checked; if any fails, Cannot save wallet.txt. is printed and the data stays in memory.

**Comparing dates.** date_to_number turns a date into one number, for example 2026-10-31 into 20261031, so two dates compare with \< and \>.

**Summary.** menu_summary adds every amount to the total income or total expenses. Expenses are also added to a calloc array at index cat_id - 1. The most expensive category is the index with the largest sum; the comparison is a strict \>, so on a tie the category created first wins.

**Period statistics.** print_period uses three calloc arrays with one element per category: income, expenses and the largest single expense. For each entry whose date number lies between the start and end (both included) it adds the amount to its category and to the totals, and counts the entry. It then prints the table with %-20s for names and %12lld for numbers, or a "No entries" line when the count is 0.

## 4. Functions in wallet.c

These 13 functions are declared in wallet.h. "Returns 1/0" means the function returns the int 1 for yes or valid and 0 for no or invalid.

| Function                                                            | Parameters                                                                                                                                         | Returns                                 | What it does                                                                                                                                                            |
|---------------------------------------------------------------------|----------------------------------------------------------------------------------------------------------------------------------------------------|-----------------------------------------|-------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| void free_db(WalletDB \*db)                                         | db: the database                                                                                                                                   | nothing                                 | Frees every category name, the pointer array and the entry array, sets the pointers to NULL and the counts to 0.                                                        |
| void exit_with_error(WalletDB \*db, const char \*message, int code) | db: the database; message: text to print; code: exit code                                                                                          | does not return                         | Prints the message, calls free_db and stops the program with exit(code).                                                                                                |
| void add_category(WalletDB \*db, const char \*name)                 | db; name: an already checked name                                                                                                                  | nothing                                 | Grows the pointer array by one with realloc, copies the name into a new block of strlen + 1 bytes and increases num_categories. Out of memory: exits with code 2.       |
| void add_entry(WalletDB \*db, Entry entry)                          | db; entry: an already checked entry                                                                                                                | nothing                                 | Grows the entry array by one with realloc, copies the entry to the end and increases num_entries. Out of memory: exits with code 2.                                     |
| int read_line(FILE \*fp, char \*line)                               | fp: stdin or the open file; line: buffer of LINE_SIZE characters                                                                                   | 1 if a line was read, 0 at end of input | Reads one line without the newline; drops characters that do not fit.                                                                                                   |
| void read_input(WalletDB \*db, char \*line)                         | db; line: buffer                                                                                                                                   | nothing                                 | Reads the user's answer with read_line(stdin, ...). At end of input prints Input closed. and exits with code 1.                                                         |
| int parse_number(const char \*text, int min, int max, int \*number) | text: the typed text; min, max: allowed range; number: where the value is stored                                                                   | 1/0                                     | Valid if the text is 1 to 9 digits and the value is between min and max.                                                                                                |
| int parse_date(const char \*text, Date \*date)                      | text; date: where the date is stored                                                                                                               | 1/0                                     | Valid if the text is a real date in the form YYYY-MM-DD with a year from 1900 to 2100, leap years included.                                                             |
| int valid_name(const char \*name)                                   | name                                                                                                                                               | 1/0                                     | Valid if the name has 1 to 20 letters, digits or underscores.                                                                                                           |
| int category_exists(const WalletDB \*db, const char \*name)         | db; name                                                                                                                                           | 1 if found, 0 if not                    | Looks for a category with exactly this name (case-sensitive).                                                                                                           |
| int parse_entry(char \*line, int num_categories, Entry \*entry)     | line: one entry line of the file (it is cut into parts in place); num_categories: highest valid category number; entry: where the result is stored | 1/0                                     | Checks a YYYY-MM-DD T amount category line and fills entry.                                                                                                             |
| void load_db(WalletDB \*db)                                         | db: an empty database                                                                                                                              | nothing                                 | Loads wallet.txt, or creates the six predefined categories if it does not exist. Prints the result; a broken file prints Cannot read wallet.txt. and exits with code 1. |
| void save_db(const WalletDB \*db)                                   | db                                                                                                                                                 | nothing                                 | Rewrites wallet.txt from memory. On any write error prints Cannot save wallet.txt.; the data stays in memory.                                                           |

## 5. Functions in main.c

These 9 functions are defined in main.c above main, so they need no prototypes in the header. Every menu function asks its questions again until the answer is valid.

| Function                                                                         | Parameters                                                                                          | Returns                                            | What it does                                                                                                                                                                                                        |
|----------------------------------------------------------------------------------|-----------------------------------------------------------------------------------------------------|----------------------------------------------------|---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| Date today(void)                                                                 | none                                                                                                | today's date                                       | Reads the system clock with time and localtime. If the clock cannot be read, returns 1900-01-01.                                                                                                                    |
| int date_to_number(Date date)                                                    | date                                                                                                | a number such as 20261031                          | Makes two dates comparable with \< and \>.                                                                                                                                                                          |
| int ask_date(WalletDB \*db, const char \*question, int allow_empty, Date \*date) | db; question: the prompt; allow_empty: 1 if Enter alone is accepted; date: where the date is stored | 1 if a date was typed, 0 if only Enter was pressed | Repeats the question until a valid date is typed, printing Invalid date. Use the format YYYY-MM-DD, such as 2026-10-31. after a wrong answer.                                                                       |
| void menu_add_entry(WalletDB \*db)                                               | db                                                                                                  | nothing                                            | Menu option 1. Asks for the date (Enter = today), type, category number and amount, shows the entry and asks for y/n. On y it calls add_entry and save_db.                                                          |
| void menu_create_category(WalletDB \*db)                                         | db                                                                                                  | nothing                                            | Menu option 2. Asks for a name until it is valid and new, or until Enter alone cancels. Then calls add_category and save_db.                                                                                        |
| void menu_summary(WalletDB \*db)                                                 | db                                                                                                  | nothing                                            | Menu option 3. Prints total income, total expenses, balance and the most expensive category, using a temporary calloc array of expense sums.                                                                        |
| void print_period(WalletDB \*db, Date start, Date end)                           | db; start, end: the period, both included                                                           | nothing                                            | Adds up income and expenses per category in the period and prints the table, or No entries between ... and ..... Also tracks the largest single expense per category in a third array (not printed, see section 6). |
| void menu_statistics(WalletDB \*db)                                              | db                                                                                                  | nothing                                            | Menu option 4. Asks for the start date (Enter cancels) and the end date until it is not earlier than the start, then calls print_period.                                                                            |
| int main(void)                                                                   | none                                                                                                | 0                                                  | Declares the database, calls load_db, runs the menu loop until option 5, calls free_db.                                                                                                                             |

## 6. Building, exit codes and limitations

Build both source files together; the program compiles with no warnings:

```sh
gcc -Wall -Wextra -pedantic -std=c99 src/main.c src/wallet.c -o wallet
```

Only the standard headers stdio.h, stdlib.h, string.h, limits.h and time.h are used.

| Exit code | When                                                                                               |
|-----------|----------------------------------------------------------------------------------------------------|
| 0         | The user chose 5) Exit.                                                                            |
| 1         | The input was closed (Input closed.) or wallet.txt exists but is broken (Cannot read wallet.txt.). |
| 2         | A memory allocation failed (Out of memory.).                                                       |

All memory is freed on every exit, including the error exits.

**Known limitations:**

- If wallet.txt exists but cannot be opened (for example, no read permission), the program treats it as missing and starts with the six predefined categories. Telling the two cases apart needs errno.h, which is outside the allowed headers.

- The largest single expense per category is calculated in print_period but not printed, because the specified table has only Income and Expenses columns. Adding one %12lld column would show it.

- Each array grows by one element per addition, so adding is linear in the number of elements. This is fast enough for a personal wallet: loading 60,000 entries takes well under a second.
