# Portfolio: Income and Expense Tracking

*Program specification · Jawsaq Zeyad Alomari · Basics of Programming 1 · BME VIK*

## 1. Objective

Wallet is a console program that keeps a record of money that comes in and money that goes out. The user adds entries one by one, assigns each entry to a category and can ask for data and statistics for any period. Between runs all data is stored in a text file. The program is written in C, runs in a terminal and talks to the user in English.

This document describes what the user sees and what Wallet does with each input. The internal organization of the code is outside the scope of this document.

## 2. Data

An entry is an income or expense. It has four fields.

**Date**. An actual date on the calendar in the format YYYY-MM-DD with a year between 1900 and 2100. Leap years follow the rule so 2028-02-29 is valid; 2027-02-29 is not.

**Type**. Income or Expense. The user enters an uppercase I or E.

**Category**. The number of an existing category.

**Amount**. A Hungarian forint total (HUF) from 1 to 999,999,999 written in digits only without spaces, commas, decimals or signs. The amount is always positive; the type determines whether the balance increases or decreases.

A category is simply a name of 1 to 20 characters made up of letters, digits and underscores, with no spaces. Names are case-sensitive, so food and Food are different categories, but the same name cannot exist twice. A category is not tied to a type: a category like Poker can have both wins as income and losses as expenses.

A new database starts with six categories in that order: Home, Food, Travel, Party, Scholarship, Salary. Categories are numbered starting at 1 in the order they were created. In this release categories and entries cannot be deleted. Categories and entries are stored in allocated memory, which grows as needed; thus their number is limited only by available memory. Aggregated sums are calculated using 64‑bit integers so they cannot overflow.

## 3. The Database File

Wallet stores the information in a text file called wallet.txt in the current directory. The file name is fixed; Wallet does not accept command-line arguments.

The file is text, with one item per line:

```
6
Home
Food
Travel
Party
Scholarship
Salary
2
2026-10-01 I 250000 5
2026-10-03 E 4500 2
```

Line 1 contains the number of categories followed by a line for each category name. The next line contains the number of entries followed by a row for each entry: date, type (I or E), amount and category number separated by a space. The entries are stored in the order they were added.

### Loading on startup

No file. If wallet.txt is not found Wallet prints: No database found in wallet.txt. Starting with an empty one. Wallet starts with a database that contains the six predefined categories. The file is created the first time something is saved.

The file is valid. Wallet loads it and prints: Loaded 6 categories and 41 entries from wallet.txt.

The file exists, but it cannot be read correctly. This includes a file that cannot be opened (for example due to lack of permissions) or a file whose contents violate the format: a category count less than 1, a negative entry count, a count that does not match the number of lines, an invalid date, a type other than I or E, an out‑of‑range amount or a category number that does not exist. Wallet prints: Cannot read wallet.txt. and exits with code 1. The file is never deleted.

### Saving

After each change (new entry or category) Wallet rewrites the entire wallet.txt file. If the file cannot be written Wallet prints: Cannot save wallet.txt. The change will remain in memory for the rest of the session, but will be lost when the program is closed.

## 4. Input rules

The program reads input one line at a time. When a user enters something invalid the program shows a single line message. Then the program asks the question again and again with no limit on how many times. The program never changes any data or stops because of an invalid input.

When the user ends the input stream for example by pressing Ctrl+D on Linux or Ctrl+Z on Windows the program prints "Input closed." and exits with code 1.

## 5. Main Menu

```
=== WALLET ===
1) Add income or expenses
2) Create a category
3) Summary
4) Statistics for a period
5) Exit
Select [1-5]:
```

The user must choose a number between 1 and 5. If the user chooses anything else the program prints "Invalid option. Enter a number from 1 to 5." Then the program shows the menu again. After each action except when the user chooses Exit the program brings back the menu.

### 5.1 Adding income or expenses

Date (YYYY-MM-DD, press Enter for today): If the user presses Enter without typing anything the program takes today’s date from the system clock and shows it, for example 2026-10-31. If the user types an invalid date or wrong format the program says "Invalid date. Use the format YYYY-MM-DD, such as 2026-10-31."

Type (I = Income, E = Expenses): If the user enters anything other than the letter I or E the program responds with a message that asks for the letter I or E.

Category: The program shows the categories as a numbered list in the order they were created then asks: "Category number:". The user must pick a number between 1 and the total number of categories. If the user picks a number that does not exist the program says "There is no such category. Choose a number from 1 to 6." (The upper limit is the number of categories; by default there are 6.)

Amount (HUF): If the user types something that is not a whole number between 1 and 999999999 the program says: "Please enter a whole number from 1 to 999999999."

After all fields are entered the program shows a summary: "Add entry: 2026-10-31 E, Food, 4500 HUF? (y/n): ". If the user types y the program stores the entry, saves the database and prints "Added entry." If the user types n the program prints "Discarded entry." If the user types anything else the program asks the same question again. The program asks for confirmation because once an entry is added it cannot be deleted later.

### 5.2 Creating a category

New category name (press Enter to cancel): If the user presses Enter without typing a name the program goes back to the menu. If the user enters a name that does not meet the rules in Section 2 the program says "Invalid name. Names must be 1 to 20 characters: letters, digits and underscores." If the user types a name that already exists the program says "The "Food" category already exists." When a new name is accepted the program prints "Created category "Gym"." The program then adds this category to the bottom of the list and saves it right away.

### 5.3 Summary

The summary shows every entry in the database no matter the date.

```
Total income: 1250000 HUF
Total expenses: 312500 HUF
Balance: 937500 HUF
Most expensive category: Food (118400 HUF)
```

The program writes numbers in digits with no commas or spaces. The balance is income minus expenses; if the balance is negative the program puts a minus sign in front. The most expensive category is the category that has the highest total expenses; income does not count. If two categories have the same expense total the program picks the one that was created first. If there are no expense entries the program shows: "Most expensive category: none (no expenses yet)". When the database is empty the program shows zeros. The program then shows the menu again.

### 5.4 Statistics for a period

The program asks for a start date: "Start Date (YYYY-MM-DD, press Enter to cancel):" and an end date: "End Date (YYYY-MM-DD):". Both dates are part of the period. If the user types an invalid date or wrong format the program handles it as described in Section 5.1; there is no default date. If the user types an end date that comes before the start date the program shows an error and asks for the end date again.

```
Period: from 2026-10-01 to 2026-10-31 (12 records)
Category                  Income    Expenses
Home                           0           0
Food                           0       18400
Travel                         0           0
Party                          0           0
Scholarship                    0           0
Salary                    250000           0
All                       250000       18400
```

Each category is shown in a row in the order it was created and then a final row called All shows the totals for every column. Income and Expenses are the sum of the entries in that category during that time period. The names are left‑aligned in a 20‑character column. The numbers are right‑aligned in 12‑character columns. If there are no entries in the period the program prints: No entries between 2026-10-01 and 2026-10-31. There is no table.

### 5.5 Exit

Selecting Exit prints: Goodbye. and closes the program with code 0. You do not lose anything because all changes are saved instantly.

## 6. Memory management

The program dynamically allocates memory for categories and entries and increases it as needed. If a memory request fails it prints: Out of memory. and exits with code 2. The database file is not affected because all previous changes have already been saved. Memory is freed before the program exits normally.


## 7. Not included

This version does not allow you to sort or search for entries and categories, use other currencies, use decimal amounts, edit or delete entries, use passwords or encryption, use category names with spaces or non‑ASCII characters, select a different file name or open multiple databases at once.

## 8. Sample Run

```
No database found in wallet.txt. Starting with an empty one.
=== WALLET ===
...
Select [1-5]: 1
Date (YYYY-MM-DD, press Enter for today): 2026-10-03
Type (I = Income, E = Expenses): E
1) Home
2) Food
3) Travel
4) Party
5) Scholarship
6) Salary
Category number: 2
Amount (HUF): 4500
Add entry: 2026-10-03 E, Food, 4500 HUF? (y/n): y
Added entry.
=== WALLET ===
...
Select [1-5]: 5
Goodbye.
```
