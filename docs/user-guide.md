# Wallet – User Guide

*Basics of Programming 1 · BME VIK*

## 1. Goal of the program

Wallet keeps track of the money you receive and spend. You record each income or expense with a date, a category and an amount in Hungarian forints (HUF). Wallet then shows your totals and balance, the category you spend most on, and income and expenses per category for any period you choose. Everything is saved automatically, so your data is still there the next time you start it.

## 2. Starting the program

Open a terminal in the folder where you want your data to be kept, and run the program:

```
wallet.exe
```

(On Linux or macOS: ./wallet.) The program takes no command-line arguments. Its first line tells you what it found:

| First message                                                | What it means                                                                                                           |
|--------------------------------------------------------------|-------------------------------------------------------------------------------------------------------------------------|
| No database found in wallet.txt. Starting with an empty one. | This is the first run in this folder. You start with six categories: Home, Food, Travel, Party, Scholarship and Salary. |
| Loaded 7 categories and 41 entries from wallet.txt.          | Your saved data was loaded.                                                                                             |
| Cannot read wallet.txt.                                      | The file exists but is damaged. The program stops without changing it; see section 4.                                   |

The main menu then appears.

## 3. Using the menu

Type a number from 1 to 5 and press Enter. Every answer is one line followed by Enter. If an answer is wrong, Wallet prints a one-line message and asks the same question again; nothing is changed. To stop at any point, end the input with Ctrl+Z then Enter on Windows (Ctrl+D on Linux); Wallet prints Input closed. and quits.

```
=== WALLET ===
1) Add income or expenses
2) Create a category
3) Summary
4) Statistics for a period
5) Exit
Select [1-5]:
```

### 1) Add income or expenses

Answer four questions, then confirm:

| Question        | What to type                                                        | Example    |
|-----------------|---------------------------------------------------------------------|------------|
| Date            | A date as YYYY-MM-DD between 1900 and 2100, or just Enter for today | 2026-10-03 |
| Type            | I for income or E for an expense (capital letter)                   | E          |
| Category number | The number shown in front of the category in the list               | 2 (Food)   |
| Amount (HUF)    | Whole forints from 1 to 999999999, digits only, no spaces or commas | 4500       |

Wallet then shows the entry, for example Add entry: 2026-10-03 E, Food, 4500 HUF? (y/n):. Type y to save it (Added entry.) or n to drop it (Discarded entry.). Check carefully: entries cannot be edited or deleted later.

### 2) Create a category

Type a new name of 1 to 20 characters using only letters, digits and underscores, with no spaces (for example Gym or Pocket_money). Names are case-sensitive, so food and Food are different, but the same name cannot be used twice. Press Enter alone to go back to the menu without creating anything. The new category gets the next number in the list.

### 3) Summary

Shows totals for all entries ever recorded:

```
Total income: 1250000 HUF
Total expenses: 312500 HUF
Balance: 937500 HUF
Most expensive category: Food (118400 HUF)
```

The balance is income minus expenses and can be negative. The most expensive category is the one with the highest total expenses.

### 4) Statistics for a period

Type a start date (or Enter alone to cancel), then an end date. Both days are included; the end date cannot be earlier than the start. Wallet shows how many entries fall in the period and a table of income and expenses for every category, with an All row of totals. If nothing falls in the period, it prints No entries between ... and ....

### 5) Exit

Prints Goodbye. and closes the program. Nothing is lost, because every change was already saved.

### Messages after a wrong answer

| Message                                                                          | Fix                                                                               |
|----------------------------------------------------------------------------------|-----------------------------------------------------------------------------------|
| Invalid option. Enter a number from 1 to 5.                                      | Type a single menu number.                                                        |
| Invalid date. Use the format YYYY-MM-DD, such as 2026-10-31.                     | Use four-digit year, two-digit month and day, with dashes, and a day that exists. |
| Invalid type. Enter the letter I or E.                                           | Type a capital I or E.                                                            |
| There is no such category. Choose a number from 1 to 6.                          | Type a number from the list.                                                      |
| Please enter a whole number from 1 to 999999999.                                 | Digits only, no sign, decimal point or spaces.                                    |
| Invalid name. Names must be 1 to 20 characters: letters, digits and underscores. | Shorten the name or remove spaces and other symbols.                              |
| The "Food" category already exists.                                              | Choose another name.                                                              |
| End date cannot be earlier than start date.                                      | Type a later end date.                                                            |

## 4. Where your data is saved and loaded

All data is kept in one text file, wallet.txt, in the folder you started the program from. The name cannot be changed. Starting Wallet from a different folder gives you a separate, empty wallet there.

- **Loading:** at startup Wallet reads wallet.txt. If it does not exist, Wallet starts with the six predefined categories and creates the file the first time you add something.

- **Saving:** after every new entry or category, Wallet rewrites the whole file at once. You never have to save by hand.

- **If saving fails** (for example, the file is read-only), Wallet prints Cannot save wallet.txt.. Your change stays available until you exit, but it is not in the file.

The file is plain text that you can open in Notepad. It holds the number of categories, one name per line, the number of entries, then one entry per line as date, type, amount and category number:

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

Editing the file by hand is not recommended. If Wallet prints Cannot read wallet.txt. at startup, the file breaks one of these rules (a wrong count, an invalid date, a type other than I or E, an amount out of range or a category number that does not exist). Wallet stops without changing the file. Fix the wrong line, or rename the file to start a new wallet; to keep your data, back up wallet.txt by copying it.

If the computer runs out of memory, Wallet prints Out of memory. and stops. Your file is safe, because every change was saved before.
